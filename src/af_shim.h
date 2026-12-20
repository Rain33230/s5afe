/* af_shim.h — compatibility definitions so all-in-one's p_af.c logic can be
 * Ported to Luminol S5P3 by Ericlin <nashlin0306@gmail.com>.
 * Upstream: Lucas-Qh-Lai / Lumix S5 All-in-One Community Contributors (MIT).
 * compiled inside a Luminol S5P3 (ABI v3) plugin. */
#ifndef AF_SHIM_H
#define AF_SHIM_H

#include <stdint.h>

/* ---- all-in-one core API subset used by p_af.c ---- */
#define S5_MOD_ABI_VERSION 4u
#define S5_PCMD_INIT       1u
#define S5_PCMD_APPLY      2u
#define S5_PCMD_UNLOAD     3u
#define S5_PCMD_TICK       4u
#define S5_PCMD_CUSTOM     6u
#define S5_PID_AF          1u
#define S5_PSTAT_NOT_LOADED     0u
#define S5_PSTAT_IDLE_OFF       1u
#define S5_PSTAT_ACTIVE         2u
#define S5_PSTAT_WAITING        3u

typedef struct {
    uint32_t abi_version;
    int      (*hook_patch_bl)(uint8_t mod_id, uint32_t src_va, uint32_t dst_va);
    uint32_t (*hook_rollback_module)(uint8_t mod_id);
    int      (*fs_read_file)(const char *path, uint8_t *dst, uint32_t max_len, uint32_t *out_len);
    void     (*dcache_clean_inv)(uint32_t addr, uint32_t bytes);
    void     (*report_status)(uint32_t plugin_id, uint8_t state_code, uint8_t reason_code,
                              uint32_t hits, uint32_t aux0, uint32_t aux1, uint32_t aux2);
} AfCoreApi;

/* ---- AF config subset used by p_af.c ---- */
typedef struct {
    uint8_t af_enhance_mode;   /* 0 stock, 1 video anti-pulse, 2 snap fast, 3 balanced */
    uint8_t af_damping_lvl;    /* 0 gentle, 1 standard, 2 strong */
    uint8_t af_cdnn_sd_en;     /* 0..10: 11-mode subject category + model selector */
    uint8_t af_afs_mode;       /* 0 stock, 1 fast, 2 precision, 3 fast+precision */
    uint8_t af_touch_track_en; /* 0 auto(AI), 1 always AI box, 2 + tap to track */
    uint8_t af_eye_prio;       /* 0 off, 1 prefer human eye(2)/body(1) boxes */
} CcState;

/* ---- live bus / box definitions (copied from all-in-one s5_shared_state.h) ---- */
#define S5_AF_LIVE_MAGIC    0x42464135u
#define S5_AF_MAX_BOXES     12u
#define S5_AF_BFLAG_ACTIVE  (1u << 0)
#define S5_AF_BFLAG_USERSEL (1u << 1)
#define S5_AF_BFLAG_COAST   (1u << 2)
#define S5_AF_TCMD_NONE     0u
#define S5_AF_TCMD_TAP      1u
#define S5_AF_TCMD_CLEAR    2u

typedef struct {
    uint16_t x1, y1, x2, y2;
    uint8_t  class_id;
    uint8_t  group_id;
    uint8_t  flags;
    uint8_t  conf_u8;
} S5AfLiveBox;

typedef struct {
    uint32_t    magic;
    uint32_t    seq;
    uint32_t    last_ts_ms;
    uint16_t    img_w;
    uint16_t    img_h;
    uint8_t     box_cnt;
    uint8_t     mode_state;
    uint8_t     pack_idx;
    uint8_t     pad0;
    S5AfLiveBox boxes[S5_AF_MAX_BOXES];
    uint32_t    tap_seq;
    uint16_t    tap_x;
    uint16_t    tap_y;
    uint8_t     tap_cmd;
    uint8_t     pad1[3];
    uint32_t    touch_select_hits;
    uint32_t    tap_track_starts;
    uint32_t    tap_track_frames;
} S5AfLiveBus;

static S5AfLiveBus s_af_live_bus;

/* ---- memory helpers (same semantics as all-in-one mod_mem.h) ---- */
static inline uint16_t mod_read_u16(uint32_t va) {
    return *(const volatile uint16_t *)(uintptr_t)(va & 0x7FFFFFFFu);
}
static inline uint32_t mod_read_u32(uint32_t va) {
    return *(const volatile uint32_t *)(uintptr_t)(va & 0x7FFFFFFFu);
}
static inline uint32_t mod_thumb_branch_u32(uint32_t src_va, uint32_t dst_va, int is_bl) {
    int32_t delta = (int32_t)((dst_va & ~1u) - ((src_va & ~1u) + 4u));
    uint32_t u = (uint32_t)delta;
    uint32_t sign = (u >> 24) & 1u;
    uint32_t i1   = (u >> 23) & 1u;
    uint32_t i2   = (u >> 22) & 1u;
    uint32_t imm10 = (u >> 12) & 0x3FFu;
    uint32_t imm11 = (u >> 1) & 0x7FFu;
    uint32_t j1 = ((i1 ^ 1u) & 1u) ^ sign;
    uint32_t j2 = ((i2 ^ 1u) & 1u) ^ sign;
    uint32_t hw1 = 0xF000u | (sign << 10) | imm10;
    uint32_t hw2 = (is_bl ? 0xD000u : 0x9000u) | (j1 << 13) | (j2 << 11) | imm11;
    return hw1 | (hw2 << 16);
}

#endif
