/* s5afe.s5p — Original-AF enhancement v0.3.3 (Luminol S5P3 / ABI v3)
 * Luminol S5P3 port, V-Log fixes: Ericlin <nashlin0306@gmail.com>
 * Upstream AF logic: Lucas-Qh-Lai / Lumix S5 All-in-One Community Contributors (MIT).
 *
 * Port of all-in-one's p_af.c AF-C/AF-S tuning with a thin ABI shim.
 * This build exposes only AF-C enhancement, damping and AF-S mode.
 * The upstream AI/CDNN code is retained in p_af_impl.inc but is disabled
 * (af_cdnn_sd_en defaults to 0); no S5_AF models are loaded or required.
 */
#include "s5_plugin_abi.h"
#include "common/s5_common.h"
#include "af_shim.h"
#include "s5afe_inc/p_af_impl.inc"

#define FOURCC_S5FE   0x45463553u /* "S5FE" */

static const S5SysSvc   *s_sys;
static const S5HookSvc  *s_hook;
static const S5FsSvc    *s_fs;
static const S5UiSvc    *s_ui;
static const S5SchedSvc *s_sched;

#define AF_SHIM_MAX_HOOKS 64u
typedef struct {
    uint8_t   mod_id;
    uint8_t   used;
    S5HookId  id;
} AfShimHook;
static AfShimHook s_hooks[AF_SHIM_MAX_HOOKS];

static AfCoreApi s_core;
static CcState   s_state;
static volatile uint8_t s_ready = 0u;
static volatile uint8_t s_applying = 0u;
static S5SchedHandle s_ui_timer = S5_SCHED_INVALID_HANDLE;

/* ---------------- shim implementations ---------------- */
static int shim_hook_patch_bl(uint8_t mod_id, uint32_t src_va, uint32_t dst_va) {
    if (!s_hook) return 0;
    for (uint32_t i = 0u; i < AF_SHIM_MAX_HOOKS; ++i) {
        if (s_hooks[i].used) continue;
        S5HookId id = S5_HOOK_INVALID_ID;
        void *next = 0;
        int rc = s_hook->hook_bl(src_va, (void *)(uintptr_t)dst_va, &id, &next);
        if (rc != S5_HOOK_OK) return 0;
        s_hooks[i].used = 1u;
        s_hooks[i].mod_id = mod_id;
        s_hooks[i].id = id;
        return 1;
    }
    return 0;
}

static uint32_t shim_hook_rollback_module(uint8_t mod_id) {
    uint32_t n = 0u;
    if (!s_hook) return 0u;
    for (uint32_t i = 0u; i < AF_SHIM_MAX_HOOKS; ++i) {
        if (s_hooks[i].used && s_hooks[i].mod_id == mod_id) {
            s_hook->hook_remove(s_hooks[i].id);
            s_hooks[i].used = 0u;
            n++;
        }
    }
    return n;
}

static int shim_fs_read_file(const char *path, uint8_t *dst, uint32_t max_len, uint32_t *out_len) {
    if (!s_fs) return 0;
    return s_fs->read_all(path, dst, max_len, out_len);
}

static void shim_dcache_clean_inv(uint32_t addr, uint32_t bytes) {
    if (s_sys) s_sys->dcache_clean_inv(addr, bytes);
}

static void shim_report_status(uint32_t plugin_id, uint8_t state_code, uint8_t reason_code,
                               uint32_t hits, uint32_t aux0, uint32_t aux1, uint32_t aux2) {
    (void)plugin_id; (void)state_code; (void)reason_code;
    (void)hits; (void)aux0; (void)aux1; (void)aux2;
}

static int shim_ui_is_open(void) {
    return (s_ui && s_ui->is_open) ? s_ui->is_open() : 0;
}

static void s5aff_ui_timer_cb(void *ctx, uint32_t now_ms) {
    (void)ctx;
    (void)now_ms;
    /* The Luminol root page (and the menukey shortcut) can stay open while
     * the stock live-view AF target overlay is still cached. */
    af_ui_clear_transient_box();
}

/* ---------------- UI callbacks ---------------- */
static void s5aff_schedule_apply(void);
static void s5aff_apply_now(void);

static int32_t cb_get_enh(void *ctx) { (void)ctx; return s_state.af_enhance_mode; }
static void    cb_set_enh(void *ctx, int32_t v) { (void)ctx; if (v < 0) v = 0; if (v > 4) v = 4; s_state.af_enhance_mode = (uint8_t)v; s5aff_schedule_apply(); }
static int32_t cb_get_damp(void *ctx) { (void)ctx; return s_state.af_damping_lvl; }
static void    cb_set_damp(void *ctx, int32_t v) { (void)ctx; if (v < 0) v = 0; if (v > 2) v = 2; s_state.af_damping_lvl = (uint8_t)v; s5aff_schedule_apply(); }
static int32_t cb_get_afs(void *ctx) { (void)ctx; return s_state.af_afs_mode; }
static void    cb_set_afs(void *ctx, int32_t v) { (void)ctx; if (v < 0) v = 0; if (v > 4) v = 4; s_state.af_afs_mode = (uint8_t)v; s5aff_schedule_apply(); }

static const char *const k_enh_labels[5]  = { "关", "视频防抽搐", "快速对焦", "均衡", "防拉风箱" };
static const char *const k_damp_labels[3] = { "轻", "标准", "强" };
static const char *const k_afs_labels[5]  = { "关", "快速", "精细", "快速+精细", "稳焦" };

/* ---------------- apply scheduling ---------------- */
static void s5aff_apply_job(void *ctx) {
    (void)ctx;
    s5aff_apply_now();
}
static void s5aff_schedule_apply(void) {
    if (!s_ready) return;
    if (s_sched) {
        (void)s_sched->post_deferred(0u, S5_SCHED_PRIO_LOW, s5aff_apply_job, 0);
    } else {
        s5aff_apply_now();
    }
}
static void s5aff_apply_now(void) {
    if (s_applying) return;
    s_applying = 1u;
    (void)paf_core_entry(&s_core, S5_PCMD_APPLY, &s_state);
    s_applying = 0u;
}

/* ---------------- lifecycle ---------------- */
static int s5aff_on_register(const S5PluginCtx *ctx) {
    if (!ctx || ctx->abi_major != S5_PLUGIN_ABI_MAJOR || !ctx->query_service) return -1;
    s_sys   = (const S5SysSvc  *)ctx->query_service(S5_SVC_SYS,  1u);
    s_hook  = (const S5HookSvc *)ctx->query_service(S5_SVC_HOOK, 1u);
    s_fs    = (const S5FsSvc   *)ctx->query_service(S5_SVC_FS,   1u);
    s_ui    = (const S5UiSvc   *)ctx->query_service(S5_SVC_UI,   1u);
    s_sched = (const S5SchedSvc*)ctx->query_service(S5_SVC_SCHED,1u);
    if (!s_sys || !s_hook || !s_fs || !s_ui) return -1;
    g_af_ui_is_open_cb = shim_ui_is_open;

    for (uint32_t i = 0u; i < AF_SHIM_MAX_HOOKS; ++i) s_hooks[i].used = 0u;
    s_core.abi_version        = S5_MOD_ABI_VERSION;
    s_core.hook_patch_bl      = shim_hook_patch_bl;
    s_core.hook_rollback_module = shim_hook_rollback_module;
    s_core.fs_read_file       = shim_fs_read_file;
    s_core.dcache_clean_inv   = shim_dcache_clean_inv;
    s_core.report_status      = shim_report_status;
    s_state.af_enhance_mode = 3u;   /* default: Balanced */
    s_state.af_damping_lvl  = 1u;   /* default: Standard */
    s_state.af_cdnn_sd_en   = 0u;   /* no custom AI subject model */
    s_state.af_afs_mode     = 0u;
    s_state.af_touch_track_en = 0u;
    s_state.af_eye_prio     = 0u;
    s_ready = 0u;

    S5UiHandle l1 = s_ui->add_l1_tab("原版对焦增强", FOURCC_S5FE);
    if (l1 < 0) return -10;

    static const S5UiItemSpec items[3] = {
        { .plugin_fourcc = FOURCC_S5FE, .item_id = 1u, .kind = S5_UI_ENUM,
          .flags = S5_UI_FLAG_PERSIST | S5_UI_FLAG_HIGHLIGHT_ON, .label = "AF-C 增强",
          .enum_labels = k_enh_labels, .enum_count = 5u, .get_val = cb_get_enh, .set_val = cb_set_enh },
        { .plugin_fourcc = FOURCC_S5FE, .item_id = 2u, .kind = S5_UI_ENUM,
          .flags = S5_UI_FLAG_PERSIST, .label = "抖动抑制",
          .enum_labels = k_damp_labels, .enum_count = 3u, .get_val = cb_get_damp, .set_val = cb_set_damp },
        { .plugin_fourcc = FOURCC_S5FE, .item_id = 3u, .kind = S5_UI_ENUM,
          .flags = S5_UI_FLAG_PERSIST, .label = "AF-S 模式",
          .enum_labels = k_afs_labels, .enum_count = 5u, .get_val = cb_get_afs, .set_val = cb_set_afs },
    };
    for (uint32_t i = 0u; i < 3u; ++i) {
        if (s_ui->register_item(l1, &items[i]) < 0) return -11 - (int)i;
    }

    (void)paf_core_entry(&s_core, S5_PCMD_INIT, &s_state);
    if (s_sched && s_sched->add_timer && s_ui_timer == S5_SCHED_INVALID_HANDLE) {
        s_ui_timer = s_sched->add_timer(100u, s5aff_ui_timer_cb, 0);
    }
    S5_SYS_LOG(s_sys, "[s5afe] original-AF enhancement plugin registered (AF tuning only, no AI subject model)\n");
    return 0;
}

static void s5aff_on_config_ready(const S5PluginCtx *ctx) {
    (void)ctx;
    __asm__ volatile("dmb sy" ::: "memory");
    s_ready = 1u;
    __asm__ volatile("dmb sy" ::: "memory");
    s5aff_schedule_apply();
}

static void s5aff_on_deinit(const S5PluginCtx *ctx, s5_deinit_reason_t reason) {
    (void)ctx;
    (void)reason;
    s_ready = 0u;
    if (s_sched && s_ui_timer != S5_SCHED_INVALID_HANDLE) {
        (void)s_sched->del_timer(s_ui_timer);
        s_ui_timer = S5_SCHED_INVALID_HANDLE;
    }
    g_af_ui_is_open_cb = 0;
    (void)paf_core_entry(&s_core, S5_PCMD_UNLOAD, &s_state);
    for (uint32_t i = 0u; i < AF_SHIM_MAX_HOOKS; ++i) {
        if (s_hooks[i].used && s_hook) { s_hook->hook_remove(s_hooks[i].id); s_hooks[i].used = 0u; }
    }
}

static const S5PluginDesc g_s5afe_desc = {
    .magic           = S5_PLUGIN_DESC_MAGIC,
    .abi_major       = S5_PLUGIN_ABI_MAJOR,
    .name            = "s5afe",
    .flags           = S5_PLG_FLAG_NONE,
    .on_register     = s5aff_on_register,
    .on_config_ready = s5aff_on_config_ready,
    .on_deinit       = s5aff_on_deinit,
};

__attribute__((section(".text.s5_plugin_entry")))
const S5PluginDesc *s5_plugin_entry(void) {
    return &g_s5afe_desc;
}
