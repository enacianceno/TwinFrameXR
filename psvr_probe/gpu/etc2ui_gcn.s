	.amdgcn_target "amdgcn-amd-amdpal--gfx701"
	.text
	.globl	nucleo                          ; -- Begin function nucleo
	.p2align	8
	.type	nucleo,@function
nucleo:                                 ; @nucleo
; %bb.0:                                ; %entry
	s_mov_b32 s18, s3
	s_mov_b32 s3, s2
	s_mov_b32 s2, s1
	s_lshl_b32 s1, s16, 3
	v_add_i32_e32 v16, vcc, s1, v0
	s_lshl_b32 s1, s17, 3
	v_add_i32_e32 v17, vcc, s1, v1
	s_and_b32 s47, s7, 0x3ff
	s_bfe_u32 s1, s7, 0xa000a
	s_mov_b32 s45, s5
	s_mov_b32 s44, s4
	v_cmp_gt_u32_e32 vcc, s47, v16
	v_cmp_gt_u32_e64 s[4:5], s1, v17
	s_mov_b32 s21, s13
	s_mov_b32 s20, s12
	s_and_b64 s[4:5], vcc, s[4:5]
	s_and_saveexec_b64 s[12:13], s[4:5]
	s_cbranch_execz .LBB0_8
; %bb.1:                                ; %if.end
	s_mov_b32 s33, s7
	s_lshl_b32 s7, s47, 2
	v_cvt_f32_u32_e32 v0, s7
	s_mov_b32 s39, s15
	s_mov_b32 s38, s14
	s_lshl_b32 s1, s1, 2
	v_div_scale_f32 v1, s[14:15], v0, v0, 1.0
	v_rcp_f32_e32 v2, v1
	v_cvt_f32_u32_e32 v6, s1
	v_lshlrev_b32_e32 v44, 2, v16
	s_mov_b32 s41, s11
	v_fma_f32 v3, -v1, v2, 1.0
	v_fma_f32 v2, v3, v2, v2
	v_div_scale_f32 v3, vcc, 1.0, v0, 1.0
	v_mul_f32_e32 v4, v3, v2
	v_fma_f32 v5, -v1, v4, v3
	v_fma_f32 v4, v5, v2, v4
	v_fma_f32 v1, -v1, v4, v3
	v_div_scale_f32 v3, s[16:17], v6, v6, 1.0
	v_rcp_f32_e32 v5, v3
	v_div_fmas_f32 v1, v1, v2, v4
	v_div_fixup_f32 v40, v1, v0, 1.0
	v_div_scale_f32 v1, vcc, 1.0, v6, 1.0
	v_fma_f32 v0, -v3, v5, 1.0
	v_fma_f32 v0, v0, v5, v5
	v_mul_f32_e32 v2, v1, v0
	v_fma_f32 v4, -v3, v2, v1
	v_fma_f32 v2, v4, v0, v2
	v_fma_f32 v1, -v3, v2, v1
	v_lshlrev_b32_e32 v4, 2, v17
	v_div_fmas_f32 v0, v1, v0, v2
	v_cvt_f32_u32_e32 v1, v44
	v_cvt_f32_u32_e32 v2, v4
	v_div_fixup_f32 v5, v0, v6, 1.0
	s_bfe_u32 s4, s6, 0x80008
	v_add_f32_e32 v0, 0.5, v1
	v_add_f32_e32 v1, 0.5, v2
	v_mul_f32_e32 v0, v40, v0
	v_mul_f32_e32 v1, v5, v1
	s_mov_b32 s40, s10
	s_mov_b32 s10, s9
	s_mov_b32 s5, 0
	s_or_b32 s9, s4, 0xa00000
	s_lshr_b32 s4, s18, 1
	v_mul_f32_e32 v2, s41, v0
	v_mul_f32_e32 v3, s21, v1
	s_and_b32 s12, s4, 0x7ffe000
	s_mov_b32 s11, s3
	s_mov_b32 s13, s5
	s_mov_b32 s14, s5
	s_mov_b32 s15, s5
	v_add_f32_e32 v2, s40, v2
	v_add_f32_e32 v3, s20, v3
	s_mov_b32 s50, 0x500000
	s_movk_i32 s48, 0x92
	s_mov_b32 s49, s5
	s_mov_b32 s51, s5
	image_sample_lz v[18:21], v[2:3], s[8:15], s[48:51] dmask:0xf
	s_and_b32 s1, s6, 0xff
	s_lshl_b32 s4, s18, 13
	v_mul_f32_e32 v0, s39, v0
	s_or_b32 s1, s1, 0xa00000
	s_and_b32 s4, s4, 0x7ffe000
	s_mov_b32 s16, s6
	s_mov_b32 s6, s5
	s_mov_b32 s7, s5
	v_add_f32_e32 v0, s38, v0
	image_sample_lz v[28:30], v[0:1], s[0:7], s[48:51] dmask:0x7
	v_or_b32_e32 v6, 1, v4
	v_cvt_f32_u32_e32 v6, v6
	v_mov_b32_e32 v12, v2
	v_mov_b32_e32 v8, v0
	v_mov_b32_e32 v14, v2
	v_add_f32_e32 v6, 0.5, v6
	v_mul_f32_e32 v9, v5, v6
	v_mul_f32_e32 v6, s21, v9
	v_add_f32_e32 v13, s20, v6
	image_sample_lz v[23:26], v[12:13], s[8:15], s[48:51] dmask:0xf
	image_sample_lz v[41:43], v[8:9], s[0:7], s[48:51] dmask:0x7
	v_or_b32_e32 v6, 2, v4
	v_cvt_f32_u32_e32 v6, v6
	v_mov_b32_e32 v10, v0
	s_lshr_b32 s18, s18, 28
	s_lshr_b32 s19, s16, 16
	v_add_f32_e32 v6, 0.5, v6
	v_mul_f32_e32 v11, v5, v6
	v_mul_f32_e32 v6, s21, v11
	v_add_f32_e32 v15, s20, v6
	image_sample_lz v[32:35], v[14:15], s[8:15], s[48:51] dmask:0xf
	image_sample_lz v[57:59], v[10:11], s[0:7], s[48:51] dmask:0x7
	s_cmp_eq_u32 s18, 1
	s_cselect_b64 s[16:17], -1, 0
	s_cmp_eq_u32 s18, 2
	v_cndmask_b32_e64 v46, 0, 1.0, s[16:17]
	s_cselect_b64 s[16:17], -1, 0
	s_cmp_eq_u32 s18, 3
	v_cndmask_b32_e64 v50, 1.0, 0, s[16:17]
	s_cselect_b64 s[16:17], -1, 0
	s_cmp_eq_u32 s19, 2
	v_or_b32_e32 v4, 3, v4
	v_cndmask_b32_e64 v51, 1.0, 0, s[16:17]
	s_cselect_b64 s[16:17], -1, 0
	s_cmp_eq_u32 s19, 1
	v_cvt_f32_u32_e32 v4, v4
	v_cndmask_b32_e64 v47, 0, 0.5, s[16:17]
	s_cselect_b64 s[16:17], -1, 0
	v_cndmask_b32_e64 v48, 1.0, 0.5, s[16:17]
	v_cmp_le_f32_e64 s[34:35], v2, v48
	v_cmp_ge_f32_e64 s[18:19], 1.0, v3
	v_cmp_le_f32_e32 vcc, 0, v3
	s_and_b64 s[16:17], s[34:35], s[18:19]
	v_add_f32_e32 v4, 0.5, v4
	s_and_b64 s[22:23], s[16:17], vcc
	v_mul_f32_e32 v5, v5, v4
	v_cndmask_b32_e64 v7, 0, v51, s[22:23]
	v_cmp_nge_f32_e64 s[36:37], v2, v47
	v_mul_f32_e32 v4, s21, v5
	v_cndmask_b32_e64 v8, v7, 0, s[36:37]
	v_add_f32_e32 v7, s20, v4
	v_mov_b32_e32 v6, v2
	v_sub_f32_e32 v52, 1.0, v46
	image_sample_lz v[36:39], v[6:7], s[8:15], s[48:51] dmask:0xf
	v_cmp_ge_f32_e64 s[22:23], 1.0, v13
	v_cmp_le_f32_e64 s[20:21], 0, v13
	s_and_b64 s[16:17], s[34:35], s[22:23]
	s_and_b64 s[24:25], s[16:17], s[20:21]
	v_cmp_ge_f32_e64 s[26:27], 1.0, v15
	s_and_b64 s[16:17], s[34:35], s[26:27]
	v_cmp_ge_f32_e64 s[30:31], 1.0, v7
	s_waitcnt vmcnt(6)
	v_mul_f32_e32 v2, v46, v21
	v_mul_f32_e32 v4, v50, v21
	v_add_f32_e32 v2, v52, v2
	v_mul_f32_e32 v4, v8, v4
	v_mul_f32_e32 v2, v8, v2
	v_sub_f32_e32 v6, 1.0, v4
	v_mov_b32_e32 v4, v0
	v_mul_f32_e32 v8, v18, v2
	image_sample_lz v[61:63], v[4:5], s[0:7], s[48:51] dmask:0x7
	s_waitcnt vmcnt(6)
	v_mul_f32_e32 v0, v28, v6
	v_add_f32_e32 v0, v8, v0
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_trunc_f32_e64 v28, |v0|
	v_mul_f32_e32 v0, v19, v2
	v_mul_f32_e32 v4, v29, v6
	v_add_f32_e32 v0, v0, v4
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_trunc_f32_e64 v22, |v0|
	v_mul_f32_e32 v0, v20, v2
	v_mul_f32_e32 v2, v30, v6
	v_add_f32_e32 v0, v0, v2
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_trunc_f32_e64 v18, |v0|
	v_cndmask_b32_e64 v0, 0, v51, s[24:25]
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v2, v46, v26
	v_cndmask_b32_e64 v0, v0, 0, s[36:37]
	v_add_f32_e32 v2, v52, v2
	v_mul_f32_e32 v4, v50, v26
	v_mul_f32_e32 v2, v0, v2
	v_mul_f32_e32 v0, v0, v4
	v_sub_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v4, v23, v2
	s_waitcnt vmcnt(4)
	v_mul_f32_e32 v6, v41, v0
	v_add_f32_e32 v4, v4, v6
	v_min_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v4, 0x437f0000, v4
	v_add_f32_e32 v4, 0.5, v4
	v_trunc_f32_e64 v29, |v4|
	v_mul_f32_e32 v4, v24, v2
	v_mul_f32_e32 v6, v42, v0
	v_mul_f32_e32 v2, v25, v2
	v_mul_f32_e32 v0, v43, v0
	v_add_f32_e32 v0, v2, v0
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_trunc_f32_e64 v19, |v0|
	v_or_b32_e32 v0, 1, v44
	v_cvt_f32_u32_e32 v0, v0
	v_add_f32_e32 v4, v4, v6
	v_min_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v4, 0x437f0000, v4
	v_add_f32_e32 v0, 0.5, v0
	v_mul_f32_e32 v0, v40, v0
	v_mul_f32_e32 v2, s41, v0
	v_add_f32_e32 v2, s40, v2
	image_sample_lz v[53:56], v[2:3], s[8:15], s[48:51] dmask:0xf
	v_mul_f32_e32 v0, s39, v0
	v_add_f32_e32 v0, s38, v0
	image_sample_lz v[41:43], v[0:1], s[0:7], s[48:51] dmask:0x7
	v_cmp_le_f32_e64 s[24:25], 0, v15
	v_add_f32_e32 v4, 0.5, v4
	s_and_b64 s[28:29], s[16:17], s[24:25]
	v_trunc_f32_e64 v23, |v4|
	v_cndmask_b32_e64 v4, 0, v51, s[28:29]
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v6, v46, v35
	v_cndmask_b32_e64 v4, v4, 0, s[36:37]
	v_add_f32_e32 v6, v52, v6
	v_mul_f32_e32 v8, v50, v35
	v_mul_f32_e32 v6, v4, v6
	v_mul_f32_e32 v4, v4, v8
	v_sub_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v8, v32, v6
	s_waitcnt vmcnt(4)
	v_mul_f32_e32 v10, v57, v4
	v_add_f32_e32 v8, v8, v10
	v_min_f32_e32 v8, 1.0, v8
	v_mul_f32_e32 v8, 0x437f0000, v8
	v_add_f32_e32 v8, 0.5, v8
	v_trunc_f32_e64 v32, |v8|
	v_mul_f32_e32 v8, v33, v6
	v_mul_f32_e32 v10, v58, v4
	v_add_f32_e32 v8, v8, v10
	v_mov_b32_e32 v12, v2
	v_min_f32_e32 v8, 1.0, v8
	v_mul_f32_e32 v4, v59, v4
	image_sample_lz v[57:60], v[12:13], s[8:15], s[48:51] dmask:0xf
	v_mul_f32_e32 v8, 0x437f0000, v8
	v_add_f32_e32 v8, 0.5, v8
	v_trunc_f32_e64 v25, |v8|
	v_mov_b32_e32 v8, v0
	image_sample_lz v[69:71], v[8:9], s[0:7], s[48:51] dmask:0x7
	v_mul_f32_e32 v6, v34, v6
	v_add_f32_e32 v4, v6, v4
	v_min_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v4, 0x437f0000, v4
	v_cmp_le_f32_e64 s[28:29], 0, v7
	s_and_b64 s[16:17], s[34:35], s[30:31]
	v_add_f32_e32 v4, 0.5, v4
	s_and_b64 s[34:35], s[16:17], s[28:29]
	v_trunc_f32_e64 v20, |v4|
	v_cndmask_b32_e64 v4, 0, v51, s[34:35]
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v6, v46, v39
	v_cndmask_b32_e64 v4, v4, 0, s[36:37]
	v_add_f32_e32 v6, v52, v6
	v_mul_f32_e32 v8, v50, v39
	v_mul_f32_e32 v6, v4, v6
	v_mul_f32_e32 v4, v4, v8
	v_sub_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v8, v36, v6
	s_waitcnt vmcnt(4)
	v_mul_f32_e32 v10, v61, v4
	v_add_f32_e32 v8, v8, v10
	v_min_f32_e32 v8, 1.0, v8
	v_mov_b32_e32 v14, v2
	v_mul_f32_e32 v8, 0x437f0000, v8
	v_mul_f32_e32 v10, v62, v4
	v_mul_f32_e32 v4, v63, v4
	image_sample_lz v[61:64], v[14:15], s[8:15], s[48:51] dmask:0xf
	v_add_f32_e32 v8, 0.5, v8
	v_trunc_f32_e64 v34, |v8|
	v_mul_f32_e32 v8, v37, v6
	v_add_f32_e32 v8, v8, v10
	v_mov_b32_e32 v10, v0
	image_sample_lz v[72:74], v[10:11], s[0:7], s[48:51] dmask:0x7
	v_mul_f32_e32 v6, v38, v6
	v_add_f32_e32 v4, v6, v4
	v_min_f32_e32 v4, 1.0, v4
	v_cmp_le_f32_e64 s[34:35], v2, v48
	v_mul_f32_e32 v4, 0x437f0000, v4
	s_and_b64 s[16:17], s[34:35], s[18:19]
	v_add_f32_e32 v4, 0.5, v4
	s_and_b64 s[36:37], s[16:17], vcc
	v_mov_b32_e32 v6, v2
	v_trunc_f32_e64 v21, |v4|
	v_cndmask_b32_e64 v4, 0, v51, s[36:37]
	v_cmp_nge_f32_e64 s[36:37], v2, v47
	image_sample_lz v[65:68], v[6:7], s[8:15], s[48:51] dmask:0xf
	s_waitcnt vmcnt(6)
	v_mul_f32_e32 v2, v46, v56
	v_min_f32_e32 v8, 1.0, v8
	v_cndmask_b32_e64 v4, v4, 0, s[36:37]
	v_add_f32_e32 v2, v52, v2
	v_mul_f32_e32 v6, v50, v56
	v_mul_f32_e32 v8, 0x437f0000, v8
	v_mul_f32_e32 v2, v4, v2
	v_mul_f32_e32 v4, v4, v6
	v_add_f32_e32 v8, 0.5, v8
	v_sub_f32_e32 v6, 1.0, v4
	v_mov_b32_e32 v4, v0
	v_trunc_f32_e64 v27, |v8|
	v_mul_f32_e32 v8, v53, v2
	image_sample_lz v[75:77], v[4:5], s[0:7], s[48:51] dmask:0x7
	s_waitcnt vmcnt(6)
	v_mul_f32_e32 v0, v41, v6
	v_add_f32_e32 v0, v8, v0
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_trunc_f32_e64 v36, |v0|
	v_mul_f32_e32 v0, v54, v2
	v_mul_f32_e32 v4, v42, v6
	v_add_f32_e32 v0, v0, v4
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_trunc_f32_e64 v30, |v0|
	v_mul_f32_e32 v0, v55, v2
	v_mul_f32_e32 v2, v43, v6
	v_add_f32_e32 v0, v0, v2
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	s_and_b64 s[16:17], s[34:35], s[22:23]
	v_add_f32_e32 v0, 0.5, v0
	s_and_b64 s[42:43], s[16:17], s[20:21]
	v_trunc_f32_e64 v24, |v0|
	v_cndmask_b32_e64 v0, 0, v51, s[42:43]
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v2, v46, v60
	v_cndmask_b32_e64 v0, v0, 0, s[36:37]
	v_add_f32_e32 v2, v52, v2
	v_mul_f32_e32 v4, v50, v60
	v_mul_f32_e32 v2, v0, v2
	v_mul_f32_e32 v0, v0, v4
	v_sub_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v4, v57, v2
	s_waitcnt vmcnt(4)
	v_mul_f32_e32 v6, v69, v0
	v_add_f32_e32 v4, v4, v6
	v_min_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v4, 0x437f0000, v4
	v_add_f32_e32 v4, 0.5, v4
	v_trunc_f32_e64 v37, |v4|
	v_mul_f32_e32 v4, v58, v2
	v_mul_f32_e32 v6, v70, v0
	v_mul_f32_e32 v2, v59, v2
	v_mul_f32_e32 v0, v71, v0
	v_add_f32_e32 v0, v2, v0
	v_or_b32_e32 v2, 2, v44
	v_cvt_f32_u32_e32 v2, v2
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_trunc_f32_e64 v26, |v0|
	v_add_f32_e32 v0, 0.5, v2
	v_mul_f32_e32 v0, v40, v0
	v_mul_f32_e32 v2, s41, v0
	v_add_f32_e32 v2, s40, v2
	image_sample_lz v[53:56], v[2:3], s[8:15], s[48:51] dmask:0xf
	v_mul_f32_e32 v0, s39, v0
	v_add_f32_e32 v0, s38, v0
	v_add_f32_e32 v4, v4, v6
	image_sample_lz v[69:71], v[0:1], s[0:7], s[48:51] dmask:0x7
	v_min_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v4, 0x437f0000, v4
	s_and_b64 s[16:17], s[34:35], s[26:27]
	v_add_f32_e32 v4, 0.5, v4
	s_and_b64 s[42:43], s[16:17], s[24:25]
	v_trunc_f32_e64 v31, |v4|
	v_cndmask_b32_e64 v4, 0, v51, s[42:43]
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v6, v46, v64
	v_cndmask_b32_e64 v4, v4, 0, s[36:37]
	v_add_f32_e32 v6, v52, v6
	v_mul_f32_e32 v8, v50, v64
	v_mul_f32_e32 v6, v4, v6
	v_mul_f32_e32 v4, v4, v8
	v_sub_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v8, v61, v6
	s_waitcnt vmcnt(4)
	v_mul_f32_e32 v10, v72, v4
	v_add_f32_e32 v8, v8, v10
	v_min_f32_e32 v8, 1.0, v8
	v_mul_f32_e32 v8, 0x437f0000, v8
	v_add_f32_e32 v8, 0.5, v8
	v_trunc_f32_e64 v39, |v8|
	v_mul_f32_e32 v8, v62, v6
	v_mul_f32_e32 v10, v73, v4
	v_add_f32_e32 v8, v8, v10
	v_mov_b32_e32 v12, v2
	v_min_f32_e32 v8, 1.0, v8
	image_sample_lz v[57:60], v[12:13], s[8:15], s[48:51] dmask:0xf
	v_mul_f32_e32 v8, 0x437f0000, v8
	v_add_f32_e32 v8, 0.5, v8
	v_trunc_f32_e64 v33, |v8|
	v_mov_b32_e32 v8, v0
	v_mul_f32_e32 v4, v74, v4
	image_sample_lz v[72:74], v[8:9], s[0:7], s[48:51] dmask:0x7
	v_mul_f32_e32 v6, v63, v6
	v_add_f32_e32 v4, v6, v4
	v_min_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v4, 0x437f0000, v4
	s_and_b64 s[16:17], s[34:35], s[30:31]
	v_add_f32_e32 v4, 0.5, v4
	s_and_b64 s[34:35], s[16:17], s[28:29]
	v_mov_b32_e32 v14, v2
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v6, v46, v68
	image_sample_lz v[61:64], v[14:15], s[8:15], s[48:51] dmask:0xf
	v_trunc_f32_e64 v12, |v4|
	v_cndmask_b32_e64 v4, 0, v51, s[34:35]
	v_cndmask_b32_e64 v4, v4, 0, s[36:37]
	v_add_f32_e32 v6, v52, v6
	v_mul_f32_e32 v8, v50, v68
	v_mul_f32_e32 v6, v4, v6
	v_mul_f32_e32 v4, v4, v8
	v_sub_f32_e32 v4, 1.0, v4
	v_mul_f32_e32 v8, v65, v6
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v10, v75, v4
	v_add_f32_e32 v8, v8, v10
	v_min_f32_e32 v8, 1.0, v8
	v_mul_f32_e32 v8, 0x437f0000, v8
	v_add_f32_e32 v8, 0.5, v8
	v_trunc_f32_e64 v41, |v8|
	v_mul_f32_e32 v8, v66, v6
	v_mul_f32_e32 v10, v76, v4
	v_mul_f32_e32 v6, v67, v6
	v_mul_f32_e32 v4, v77, v4
	v_add_f32_e32 v8, v8, v10
	v_add_f32_e32 v4, v6, v4
	v_min_f32_e32 v8, 1.0, v8
	v_min_f32_e32 v4, 1.0, v4
	v_cmp_le_f32_e64 s[34:35], v2, v48
	v_mul_f32_e32 v8, 0x437f0000, v8
	v_mul_f32_e32 v4, 0x437f0000, v4
	s_and_b64 s[16:17], s[34:35], s[18:19]
	v_add_f32_e32 v8, 0.5, v8
	v_add_f32_e32 v4, 0.5, v4
	s_and_b64 s[36:37], s[16:17], vcc
	v_mov_b32_e32 v6, v2
	v_trunc_f32_e64 v35, |v8|
	v_trunc_f32_e64 v8, |v4|
	v_cndmask_b32_e64 v4, 0, v51, s[36:37]
	v_cmp_nge_f32_e64 s[36:37], v2, v47
	image_sample_lz v[65:68], v[6:7], s[8:15], s[48:51] dmask:0xf
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v2, v46, v56
	v_cndmask_b32_e64 v4, v4, 0, s[36:37]
	v_add_f32_e32 v2, v52, v2
	v_mul_f32_e32 v6, v50, v56
	v_mul_f32_e32 v2, v4, v2
	v_mul_f32_e32 v4, v4, v6
	v_mov_b32_e32 v10, v0
	v_sub_f32_e32 v6, 1.0, v4
	v_mov_b32_e32 v4, v0
	image_sample_lz v[75:77], v[10:11], s[0:7], s[48:51] dmask:0x7
	v_mul_f32_e32 v10, v53, v2
	image_sample_lz v[78:80], v[4:5], s[0:7], s[48:51] dmask:0x7
	s_waitcnt vmcnt(6)
	v_mul_f32_e32 v0, v69, v6
	v_add_f32_e32 v0, v10, v0
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_mul_f32_e32 v14, v54, v2
	v_trunc_f32_e64 v42, |v0|
	v_mul_f32_e32 v0, v70, v6
	v_add_f32_e32 v0, v14, v0
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_mul_f32_e32 v2, v55, v2
	v_trunc_f32_e64 v14, |v0|
	v_mul_f32_e32 v0, v71, v6
	v_add_f32_e32 v0, v2, v0
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	s_and_b64 s[16:17], s[34:35], s[22:23]
	v_add_f32_e32 v0, 0.5, v0
	s_and_b64 s[42:43], s[16:17], s[20:21]
	v_trunc_f32_e64 v4, |v0|
	v_cndmask_b32_e64 v0, 0, v51, s[42:43]
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v2, v46, v60
	v_cndmask_b32_e64 v0, v0, 0, s[36:37]
	v_add_f32_e32 v2, v52, v2
	v_mul_f32_e32 v6, v50, v60
	v_mul_f32_e32 v2, v0, v2
	v_mul_f32_e32 v0, v0, v6
	v_sub_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v6, v57, v2
	s_waitcnt vmcnt(4)
	v_mul_f32_e32 v10, v72, v0
	v_add_f32_e32 v6, v6, v10
	v_min_f32_e32 v6, 1.0, v6
	v_mul_f32_e32 v6, 0x437f0000, v6
	v_add_f32_e32 v6, 0.5, v6
	v_trunc_f32_e64 v43, |v6|
	v_mul_f32_e32 v6, v58, v2
	v_mul_f32_e32 v10, v73, v0
	v_mul_f32_e32 v2, v59, v2
	v_mul_f32_e32 v0, v74, v0
	v_add_f32_e32 v0, v2, v0
	v_or_b32_e32 v2, 3, v44
	v_add_f32_e32 v6, v6, v10
	v_cvt_f32_u32_e32 v2, v2
	v_min_f32_e32 v6, 1.0, v6
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v6, 0x437f0000, v6
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v6, 0.5, v6
	v_add_f32_e32 v0, 0.5, v0
	v_trunc_f32_e64 v38, |v6|
	v_trunc_f32_e64 v6, |v0|
	v_add_f32_e32 v0, 0.5, v2
	v_mul_f32_e32 v0, v40, v0
	v_mul_f32_e32 v2, s41, v0
	v_add_f32_e32 v2, s40, v2
	image_sample_lz v[53:56], v[2:3], s[8:15], s[48:51] dmask:0xf
	v_mul_f32_e32 v0, s39, v0
	v_add_f32_e32 v0, s38, v0
	image_sample_lz v[69:71], v[0:1], s[0:7], s[48:51] dmask:0x7
	s_and_b64 s[16:17], s[34:35], s[26:27]
	s_and_b64 s[40:41], s[16:17], s[24:25]
	v_cndmask_b32_e64 v3, 0, v51, s[40:41]
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v1, v46, v64
	v_cndmask_b32_e64 v3, v3, 0, s[36:37]
	v_add_f32_e32 v1, v52, v1
	v_mul_f32_e32 v10, v50, v64
	v_mul_f32_e32 v1, v3, v1
	v_mul_f32_e32 v3, v3, v10
	v_sub_f32_e32 v3, 1.0, v3
	v_mul_f32_e32 v10, v61, v1
	s_and_b64 s[16:17], s[34:35], s[30:31]
	s_and_b64 s[34:35], s[16:17], s[28:29]
	s_waitcnt vmcnt(3)
	v_mul_f32_e32 v40, v75, v3
	v_add_f32_e32 v10, v10, v40
	v_min_f32_e32 v10, 1.0, v10
	v_mul_f32_e32 v10, 0x437f0000, v10
	v_add_f32_e32 v10, 0.5, v10
	v_trunc_f32_e64 v44, |v10|
	v_mul_f32_e32 v10, v62, v1
	v_mul_f32_e32 v40, v76, v3
	v_mul_f32_e32 v1, v63, v1
	v_mul_f32_e32 v3, v77, v3
	v_add_f32_e32 v10, v10, v40
	v_add_f32_e32 v1, v1, v3
	v_min_f32_e32 v10, 1.0, v10
	v_min_f32_e32 v1, 1.0, v1
	v_mul_f32_e32 v10, 0x437f0000, v10
	v_mul_f32_e32 v1, 0x437f0000, v1
	v_add_f32_e32 v10, 0.5, v10
	v_add_f32_e32 v1, 0.5, v1
	v_trunc_f32_e64 v40, |v10|
	v_mov_b32_e32 v3, v13
	v_trunc_f32_e64 v10, |v1|
	v_cndmask_b32_e64 v1, 0, v51, s[34:35]
	image_sample_lz v[57:60], v[2:3], s[8:15], s[48:51] dmask:0xf
	v_cndmask_b32_e64 v3, v1, 0, s[36:37]
	v_mov_b32_e32 v1, v9
	image_sample_lz v[72:74], v[0:1], s[0:7], s[48:51] dmask:0x7
	v_mul_f32_e32 v1, v46, v68
	v_add_f32_e32 v1, v52, v1
	v_mul_f32_e32 v9, v50, v68
	v_mul_f32_e32 v1, v3, v1
	v_mul_f32_e32 v3, v3, v9
	v_sub_f32_e32 v3, 1.0, v3
	v_mul_f32_e32 v9, v65, v1
	s_waitcnt vmcnt(4)
	v_mul_f32_e32 v13, v78, v3
	v_add_f32_e32 v9, v9, v13
	v_min_f32_e32 v9, 1.0, v9
	v_mul_f32_e32 v9, 0x437f0000, v9
	v_add_f32_e32 v9, 0.5, v9
	v_trunc_f32_e64 v45, |v9|
	v_mul_f32_e32 v9, v66, v1
	v_mul_f32_e32 v13, v79, v3
	v_add_f32_e32 v9, v9, v13
	v_min_f32_e32 v9, 1.0, v9
	v_mul_f32_e32 v9, 0x437f0000, v9
	v_add_f32_e32 v9, 0.5, v9
	v_trunc_f32_e64 v13, |v9|
	v_mul_f32_e32 v1, v67, v1
	v_mul_f32_e32 v9, v80, v3
	v_add_f32_e32 v1, v1, v9
	v_min_f32_e32 v1, 1.0, v1
	v_mov_b32_e32 v3, v15
	v_mul_f32_e32 v1, 0x437f0000, v1
	v_cmp_le_f32_e64 s[34:35], v2, v48
	image_sample_lz v[61:64], v[2:3], s[8:15], s[48:51] dmask:0xf
	v_add_f32_e32 v1, 0.5, v1
	s_and_b64 s[16:17], s[34:35], s[18:19]
	v_trunc_f32_e64 v9, |v1|
	v_mov_b32_e32 v1, v11
	s_and_b64 vcc, s[16:17], vcc
	image_sample_lz v[75:77], v[0:1], s[0:7], s[48:51] dmask:0x7
	v_cndmask_b32_e32 v1, 0, v51, vcc
	v_cmp_nge_f32_e32 vcc, v2, v47
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v3, v46, v56
	v_cndmask_b32_e64 v1, v1, 0, vcc
	v_add_f32_e32 v3, v52, v3
	v_mul_f32_e32 v11, v1, v3
	v_mul_f32_e32 v3, v50, v56
	v_mul_f32_e32 v1, v1, v3
	v_sub_f32_e32 v15, 1.0, v1
	v_mul_f32_e32 v1, v53, v11
	s_waitcnt vmcnt(4)
	v_mul_f32_e32 v3, v69, v15
	v_add_f32_e32 v1, v1, v3
	v_min_f32_e32 v1, 1.0, v1
	v_mul_f32_e32 v1, 0x437f0000, v1
	v_add_f32_e32 v1, 0.5, v1
	v_trunc_f32_e64 v47, |v1|
	v_mul_f32_e32 v1, v54, v11
	v_mul_f32_e32 v3, v70, v15
	v_add_f32_e32 v1, v1, v3
	v_mov_b32_e32 v3, v7
	image_sample_lz v[65:68], v[2:3], s[8:15], s[48:51] dmask:0xf
	v_min_f32_e32 v1, 1.0, v1
	v_mul_f32_e32 v1, 0x437f0000, v1
	v_add_f32_e32 v1, 0.5, v1
	v_trunc_f32_e64 v7, |v1|
	v_mov_b32_e32 v1, v5
	v_mul_f32_e32 v2, v55, v11
	image_sample_lz v[53:55], v[0:1], s[0:7], s[48:51] dmask:0x7
	v_mul_f32_e32 v0, v71, v15
	v_add_f32_e32 v0, v2, v0
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	s_and_b64 s[0:1], s[34:35], s[22:23]
	v_add_f32_e32 v0, 0.5, v0
	s_and_b64 s[0:1], s[0:1], s[20:21]
	v_trunc_f32_e64 v1, |v0|
	v_cndmask_b32_e64 v0, 0, v51, s[0:1]
	v_cndmask_b32_e64 v0, v0, 0, vcc
	s_and_b64 s[0:1], s[34:35], s[26:27]
	s_and_b64 s[0:1], s[0:1], s[24:25]
	v_add_f32_e32 v56, v32, v34
	v_add_f32_e32 v56, v56, v39
	s_waitcnt vmcnt(5)
	v_mul_f32_e32 v2, v46, v60
	v_add_f32_e32 v2, v52, v2
	v_mul_f32_e32 v3, v50, v60
	v_mul_f32_e32 v2, v0, v2
	v_mul_f32_e32 v0, v0, v3
	v_sub_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v3, v57, v2
	s_waitcnt vmcnt(4)
	v_mul_f32_e32 v5, v72, v0
	v_add_f32_e32 v3, v3, v5
	v_min_f32_e32 v3, 1.0, v3
	v_mul_f32_e32 v3, 0x437f0000, v3
	v_add_f32_e32 v3, 0.5, v3
	v_trunc_f32_e64 v48, |v3|
	v_mul_f32_e32 v3, v58, v2
	v_mul_f32_e32 v5, v73, v0
	v_mul_f32_e32 v2, v59, v2
	v_mul_f32_e32 v0, v74, v0
	v_add_f32_e32 v3, v3, v5
	v_add_f32_e32 v0, v2, v0
	v_min_f32_e32 v3, 1.0, v3
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v3, 0x437f0000, v3
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v3, 0.5, v3
	v_add_f32_e32 v0, 0.5, v0
	v_trunc_f32_e64 v5, |v3|
	v_trunc_f32_e64 v2, |v0|
	v_cndmask_b32_e64 v0, 0, v51, s[0:1]
	v_cndmask_b32_e64 v0, v0, 0, vcc
	s_and_b64 s[0:1], s[34:35], s[30:31]
	s_and_b64 s[0:1], s[0:1], s[28:29]
	s_waitcnt vmcnt(3)
	v_mul_f32_e32 v3, v46, v64
	v_add_f32_e32 v3, v52, v3
	v_mul_f32_e32 v11, v50, v64
	v_mul_f32_e32 v3, v0, v3
	v_mul_f32_e32 v0, v0, v11
	v_sub_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v11, v61, v3
	s_waitcnt vmcnt(2)
	v_mul_f32_e32 v15, v75, v0
	v_add_f32_e32 v11, v11, v15
	v_min_f32_e32 v11, 1.0, v11
	v_mul_f32_e32 v11, 0x437f0000, v11
	v_add_f32_e32 v11, 0.5, v11
	v_trunc_f32_e64 v49, |v11|
	v_mul_f32_e32 v11, v62, v3
	v_mul_f32_e32 v15, v76, v0
	v_mul_f32_e32 v3, v63, v3
	v_mul_f32_e32 v0, v77, v0
	v_add_f32_e32 v0, v3, v0
	v_min_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v0, 0.5, v0
	v_add_f32_e32 v11, v11, v15
	v_trunc_f32_e64 v3, |v0|
	v_cndmask_b32_e64 v0, 0, v51, s[0:1]
	v_cndmask_b32_e64 v0, v0, 0, vcc
	v_add_f32_e32 v57, v25, v27
	v_add_f32_e32 v59, v42, v43
	s_waitcnt vmcnt(1)
	v_mul_f32_e32 v15, v46, v68
	v_add_f32_e32 v15, v52, v15
	v_mul_f32_e32 v46, v0, v15
	v_mul_f32_e32 v15, v50, v68
	v_mul_f32_e32 v0, v0, v15
	v_sub_f32_e32 v0, 1.0, v0
	v_mul_f32_e32 v15, v65, v46
	s_waitcnt vmcnt(0)
	v_mul_f32_e32 v50, v53, v0
	v_add_f32_e32 v15, v15, v50
	v_min_f32_e32 v15, 1.0, v15
	v_mul_f32_e32 v15, 0x437f0000, v15
	v_add_f32_e32 v15, 0.5, v15
	v_trunc_f32_e64 v50, |v15|
	v_mul_f32_e32 v15, v66, v46
	v_mul_f32_e32 v51, v54, v0
	v_mul_f32_e32 v46, v67, v46
	v_mul_f32_e32 v0, v55, v0
	v_add_f32_e32 v15, v15, v51
	v_add_f32_e32 v0, v46, v0
	v_add_f32_e32 v46, v28, v29
	v_add_f32_e32 v51, v22, v23
	v_add_f32_e32 v52, v18, v19
	v_add_f32_e32 v53, v46, v32
	v_add_f32_e32 v54, v51, v25
	v_add_f32_e32 v60, v14, v38
	v_min_f32_e32 v11, 1.0, v11
	v_add_f32_e32 v55, v52, v20
	v_add_f32_e32 v53, v53, v34
	v_add_f32_e32 v54, v54, v27
	v_add_f32_e32 v57, v57, v33
	v_add_f32_e32 v59, v59, v44
	v_add_f32_e32 v60, v60, v40
	v_mul_f32_e32 v11, 0x437f0000, v11
	v_min_f32_e32 v15, 1.0, v15
	v_add_f32_e32 v55, v55, v21
	v_add_f32_e32 v53, v53, v36
	v_add_f32_e32 v54, v54, v30
	v_add_f32_e32 v56, v56, v41
	v_add_f32_e32 v57, v57, v35
	v_add_f32_e32 v59, v59, v45
	v_add_f32_e32 v60, v60, v13
	v_add_f32_e32 v11, 0.5, v11
	v_mul_f32_e32 v15, 0x437f0000, v15
	v_add_f32_e32 v55, v55, v24
	v_add_f32_e32 v46, v46, v36
	v_add_f32_e32 v51, v51, v30
	v_add_f32_e32 v53, v53, v37
	v_add_f32_e32 v54, v54, v31
	v_add_f32_e32 v56, v56, v44
	v_add_f32_e32 v57, v57, v40
	v_add_f32_e32 v59, v59, v47
	v_add_f32_e32 v60, v60, v7
	v_trunc_f32_e64 v11, |v11|
	v_add_f32_e32 v15, 0.5, v15
	v_add_f32_e32 v58, v20, v21
	v_add_f32_e32 v52, v52, v24
	v_add_f32_e32 v55, v55, v26
	v_add_f32_e32 v46, v46, v37
	v_add_f32_e32 v51, v51, v31
	v_add_f32_e32 v53, v53, v39
	v_add_f32_e32 v54, v54, v33
	v_add_f32_e32 v61, v4, v6
	v_add_f32_e32 v56, v56, v45
	v_add_f32_e32 v57, v57, v13
	v_add_f32_e32 v59, v59, v48
	v_add_f32_e32 v60, v60, v5
	v_trunc_f32_e64 v15, |v15|
	v_add_f32_e32 v52, v52, v26
	v_add_f32_e32 v55, v55, v12
	v_add_f32_e32 v58, v58, v12
	v_add_f32_e32 v53, v53, v41
	v_add_f32_e32 v54, v54, v35
	v_add_f32_e32 v46, v46, v42
	v_add_f32_e32 v51, v51, v14
	v_add_f32_e32 v61, v61, v10
	v_add_f32_e32 v59, v59, v49
	v_add_f32_e32 v60, v60, v11
	v_add_f32_e32 v56, v56, v49
	v_add_f32_e32 v57, v57, v11
	v_min_f32_e32 v0, 1.0, v0
	v_add_f32_e32 v55, v55, v8
	v_add_f32_e32 v58, v58, v8
	v_add_f32_e32 v52, v52, v4
	v_add_f32_e32 v46, v46, v43
	v_add_f32_e32 v51, v51, v38
	v_add_f32_e32 v61, v61, v9
	v_add_f32_e32 v59, v59, v50
	v_add_f32_e32 v62, v60, v15
	v_add_f32_e32 v63, v56, v50
	v_add_f32_e32 v64, v57, v15
	v_mul_f32_e32 v57, 0x3e000000, v53
	v_mul_f32_e32 v56, 0x3e000000, v54
	v_mul_f32_e32 v0, 0x437f0000, v0
	v_add_f32_e32 v52, v52, v6
	v_add_f32_e32 v58, v58, v10
	v_add_f32_e32 v61, v61, v1
	v_add_f32_e32 v46, v46, v47
	v_add_f32_e32 v51, v51, v7
	v_mul_f32_e32 v55, 0x3e000000, v55
	v_mul_f32_e32 v60, 0x3e000000, v59
	v_mul_f32_e32 v59, 0x3e000000, v62
	v_sub_f32_e32 v54, v28, v57
	v_sub_f32_e32 v62, v22, v56
	v_add_f32_e32 v0, 0.5, v0
	v_add_f32_e32 v58, v58, v9
	v_add_f32_e32 v52, v52, v1
	v_add_f32_e32 v61, v61, v2
	v_add_f32_e32 v46, v46, v48
	v_add_f32_e32 v51, v51, v5
	v_mul_f32_e32 v53, 0x3e000000, v64
	v_sub_f32_e32 v64, v18, v55
	v_mul_f32_e32 v54, v54, v54
	v_mul_f32_e32 v62, v62, v62
	v_trunc_f32_e64 v0, |v0|
	v_add_f32_e32 v52, v52, v2
	v_add_f32_e32 v61, v61, v3
	v_add_f32_e32 v58, v58, v3
	v_mul_f32_e32 v46, 0x3e000000, v46
	v_mul_f32_e32 v51, 0x3e000000, v51
	v_add_f32_e32 v54, v54, v62
	v_mul_f32_e32 v62, v64, v64
	v_add_f32_e32 v61, v61, v0
	v_add_f32_e32 v65, v58, v0
	v_mul_f32_e32 v52, 0x3e000000, v52
	v_add_f32_e32 v54, v62, v54
	v_sub_f32_e32 v62, v28, v46
	v_sub_f32_e32 v64, v22, v51
	v_mul_f32_e32 v58, 0x3e000000, v61
	v_mul_f32_e32 v61, 0x3e000000, v63
	v_mul_f32_e32 v63, 0x3e000000, v65
	v_sub_f32_e32 v65, v18, v52
	v_mul_f32_e32 v62, v62, v62
	v_mul_f32_e32 v64, v64, v64
	v_add_f32_e32 v62, v62, v64
	v_mul_f32_e32 v64, v65, v65
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v29, v57
	v_sub_f32_e32 v65, v23, v56
	v_sub_f32_e32 v66, v19, v55
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v54, v64
	v_sub_f32_e32 v64, v29, v46
	v_sub_f32_e32 v65, v23, v51
	v_sub_f32_e32 v66, v19, v52
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v62, v64
	v_sub_f32_e32 v64, v32, v57
	v_sub_f32_e32 v65, v25, v56
	v_sub_f32_e32 v66, v20, v55
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v32, v61
	v_sub_f32_e32 v65, v25, v53
	v_sub_f32_e32 v66, v20, v63
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v62, v64
	v_sub_f32_e32 v64, v34, v57
	v_sub_f32_e32 v65, v27, v56
	v_sub_f32_e32 v66, v21, v55
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v34, v61
	v_sub_f32_e32 v65, v27, v53
	v_sub_f32_e32 v66, v21, v63
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v36, v57
	v_sub_f32_e32 v65, v30, v56
	v_sub_f32_e32 v66, v24, v55
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v36, v46
	v_sub_f32_e32 v65, v30, v51
	v_sub_f32_e32 v66, v24, v52
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v37, v57
	v_sub_f32_e32 v65, v31, v56
	v_sub_f32_e32 v66, v26, v55
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v37, v46
	v_sub_f32_e32 v65, v31, v51
	v_sub_f32_e32 v66, v26, v52
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v39, v57
	v_sub_f32_e32 v65, v33, v56
	v_sub_f32_e32 v66, v12, v55
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v39, v61
	v_sub_f32_e32 v65, v33, v53
	v_sub_f32_e32 v66, v12, v63
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v41, v57
	v_sub_f32_e32 v65, v35, v56
	v_sub_f32_e32 v66, v8, v55
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v41, v61
	v_sub_f32_e32 v65, v35, v53
	v_sub_f32_e32 v66, v8, v63
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v42, v60
	v_sub_f32_e32 v65, v14, v59
	v_sub_f32_e32 v66, v4, v58
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v54, v64
	v_sub_f32_e32 v64, v42, v46
	v_sub_f32_e32 v65, v14, v51
	v_sub_f32_e32 v66, v4, v52
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v43, v60
	v_sub_f32_e32 v65, v38, v59
	v_sub_f32_e32 v66, v6, v58
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v43, v46
	v_sub_f32_e32 v65, v38, v51
	v_sub_f32_e32 v66, v6, v52
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v44, v60
	v_sub_f32_e32 v65, v40, v59
	v_sub_f32_e32 v66, v10, v58
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v44, v61
	v_sub_f32_e32 v65, v40, v53
	v_sub_f32_e32 v66, v10, v63
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v45, v60
	v_sub_f32_e32 v65, v13, v59
	v_sub_f32_e32 v66, v9, v58
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v45, v61
	v_sub_f32_e32 v65, v13, v53
	v_sub_f32_e32 v66, v9, v63
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v47, v60
	v_sub_f32_e32 v65, v7, v59
	v_sub_f32_e32 v66, v1, v58
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v47, v46
	v_sub_f32_e32 v65, v7, v51
	v_sub_f32_e32 v66, v1, v52
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v48, v60
	v_sub_f32_e32 v65, v5, v59
	v_sub_f32_e32 v66, v2, v58
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v48, v46
	v_sub_f32_e32 v65, v5, v51
	v_sub_f32_e32 v66, v2, v52
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v49, v60
	v_sub_f32_e32 v65, v11, v59
	v_sub_f32_e32 v66, v3, v58
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v49, v61
	v_sub_f32_e32 v65, v11, v53
	v_sub_f32_e32 v66, v3, v63
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_sub_f32_e32 v64, v50, v60
	v_sub_f32_e32 v65, v15, v59
	v_sub_f32_e32 v66, v0, v58
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v54, v64, v54
	v_sub_f32_e32 v64, v50, v61
	v_sub_f32_e32 v65, v15, v53
	v_sub_f32_e32 v66, v0, v63
	v_mul_f32_e32 v64, v64, v64
	v_mul_f32_e32 v65, v65, v65
	v_add_f32_e32 v64, v64, v65
	v_mul_f32_e32 v65, v66, v66
	v_add_f32_e32 v64, v65, v64
	v_add_f32_e32 v62, v64, v62
	v_cmp_lt_f32_e64 s[14:15], v62, v54
	v_cmp_nlt_f32_e64 s[20:21], v62, v54
	v_cndmask_b32_e64 v62, v57, v46, s[14:15]
	v_mul_f32_e32 v46, 0x3df8f8f9, v62
	v_cndmask_b32_e64 v54, v56, v51, s[14:15]
	v_add_f32_e32 v46, 0.5, v46
	v_cvt_u32_f32_e32 v65, v46
	v_mul_f32_e32 v46, 0x3df8f8f9, v54
	v_cndmask_b32_e64 v52, v55, v52, s[14:15]
	v_add_f32_e32 v46, 0.5, v46
	v_cndmask_b32_e64 v51, v58, v63, s[14:15]
	v_cvt_u32_f32_e32 v63, v46
	v_mul_f32_e32 v46, 0x3df8f8f9, v52
	v_cndmask_b32_e64 v61, v60, v61, s[14:15]
	v_add_f32_e32 v46, 0.5, v46
	v_cvt_u32_f32_e32 v64, v46
	v_mul_f32_e32 v46, 0x3df8f8f9, v61
	v_cndmask_b32_e64 v53, v59, v53, s[14:15]
	v_add_f32_e32 v46, 0.5, v46
	v_cvt_u32_f32_e32 v77, v46
	v_mul_f32_e32 v46, 0x3df8f8f9, v53
	v_add_f32_e32 v46, 0.5, v46
	v_cvt_u32_f32_e32 v76, v46
	v_mul_f32_e32 v46, 0x3df8f8f9, v51
	v_add_f32_e32 v46, 0.5, v46
	v_cvt_u32_f32_e32 v75, v46
	v_sub_i32_e32 v74, vcc, v77, v65
	v_sub_i32_e32 v73, vcc, v76, v63
	v_sub_i32_e32 v69, vcc, v75, v64
	v_add_i32_e32 v46, vcc, -4, v74
	v_add_i32_e32 v66, vcc, -4, v73
	v_add_i32_e32 v67, vcc, -4, v69
	v_min3_u32 v46, v67, v66, v46
	v_cmp_lt_u32_e32 vcc, -9, v46
                                        ; implicit-def: $vgpr46
                                        ; implicit-def: $vgpr70
                                        ; implicit-def: $vgpr71
                                        ; implicit-def: $vgpr72
                                        ; implicit-def: $vgpr66
                                        ; implicit-def: $vgpr67
                                        ; implicit-def: $vgpr68
	s_and_saveexec_b64 s[0:1], vcc
	s_xor_b64 s[0:1], exec, s[0:1]
	s_cbranch_execz .LBB0_3
; %bb.2:                                ; %if.then.i
	v_lshlrev_b32_e32 v46, 3, v65
	v_ashrrev_i32_e32 v51, 2, v65
	v_or_b32_e32 v46, v46, v51
	v_cvt_f32_i32_e32 v70, v46
	v_lshlrev_b32_e32 v46, 3, v63
	v_ashrrev_i32_e32 v51, 2, v63
	v_or_b32_e32 v46, v46, v51
	v_cvt_f32_i32_e32 v71, v46
	v_lshlrev_b32_e32 v46, 3, v64
	v_ashrrev_i32_e32 v51, 2, v64
	v_or_b32_e32 v46, v46, v51
	v_cvt_f32_i32_e32 v72, v46
	v_lshlrev_b32_e32 v46, 3, v77
	v_ashrrev_i32_e32 v51, 2, v77
	v_or_b32_e32 v46, v46, v51
	v_cvt_f32_i32_e32 v66, v46
	v_lshlrev_b32_e32 v46, 3, v76
	v_ashrrev_i32_e32 v51, 2, v76
	v_or_b32_e32 v46, v46, v51
	v_cvt_f32_i32_e32 v67, v46
	v_lshlrev_b32_e32 v46, 3, v75
	v_ashrrev_i32_e32 v51, 2, v75
	v_or_b32_e32 v46, v46, v51
	v_lshlrev_b32_e32 v51, 24, v74
	v_cvt_f32_i32_e32 v68, v46
	v_lshlrev_b32_e32 v46, 27, v65
	v_and_b32_e32 v51, 0x7000000, v51
	v_or_b32_e32 v46, v51, v46
	v_lshlrev_b32_e32 v51, 19, v63
	v_lshlrev_b32_e32 v52, 16, v73
	v_lshlrev_b32_e32 v53, 11, v64
	v_and_b32_e32 v52, 0x70000, v52
	v_lshlrev_b32_e32 v54, 8, v69
	v_or_b32_e32 v51, v51, v53
	v_and_b32_e32 v54, 0x700, v54
	v_or_b32_e32 v51, v51, v52
	v_or_b32_e32 v51, v51, v54
	v_or_b32_e32 v46, v51, v46
	v_or_b32_e32 v46, 2, v46
                                        ; implicit-def: $vgpr62
                                        ; implicit-def: $vgpr54
                                        ; implicit-def: $vgpr52
                                        ; implicit-def: $vgpr61
                                        ; implicit-def: $vgpr53
                                        ; implicit-def: $vgpr51
.LBB0_3:                                ; %Flow
	s_andn2_saveexec_b64 s[0:1], s[0:1]
	s_cbranch_execz .LBB0_5
; %bb.4:                                ; %if.else.i
	v_mul_f32_e32 v46, 0x3d70f0f1, v62
	v_mul_f32_e32 v54, 0x3d70f0f1, v54
	v_add_f32_e32 v46, 0.5, v46
	v_add_f32_e32 v54, 0.5, v54
	v_cvt_u32_f32_e32 v46, v46
	v_cvt_u32_f32_e32 v54, v54
	v_mul_f32_e32 v52, 0x3d70f0f1, v52
	v_mul_f32_e32 v61, 0x3d70f0f1, v61
	v_mul_f32_e32 v53, 0x3d70f0f1, v53
	v_mul_f32_e32 v51, 0x3d70f0f1, v51
	v_add_f32_e32 v52, 0.5, v52
	v_add_f32_e32 v61, 0.5, v61
	v_add_f32_e32 v53, 0.5, v53
	v_add_f32_e32 v51, 0.5, v51
	v_cvt_u32_f32_e32 v52, v52
	v_cvt_u32_f32_e32 v61, v61
	v_cvt_u32_f32_e32 v53, v53
	v_mul_lo_u32 v62, v46, 17
	v_mul_lo_u32 v63, v54, 17
	v_cvt_u32_f32_e32 v51, v51
	v_mul_lo_u32 v64, v53, 17
	v_cvt_f32_u32_e32 v70, v62
	v_cvt_f32_u32_e32 v71, v63
	v_mul_lo_u32 v62, v52, 17
	v_mul_lo_u32 v63, v61, 17
	v_mul_lo_u32 v65, v51, 17
	v_lshlrev_b32_e32 v54, 20, v54
	v_lshlrev_b32_e32 v52, 12, v52
	v_lshlrev_b32_e32 v46, 28, v46
	v_or_b32_e32 v52, v54, v52
	v_cvt_f32_u32_e32 v72, v62
	v_cvt_f32_u32_e32 v66, v63
	v_cvt_f32_u32_e32 v67, v64
	v_cvt_f32_u32_e32 v68, v65
	v_lshlrev_b32_e32 v51, 8, v51
	v_or_b32_e32 v46, v52, v46
	v_lshlrev_b32_e32 v53, 16, v53
	v_or_b32_e32 v46, v46, v51
	v_lshlrev_b32_e32 v61, 24, v61
	v_or_b32_e32 v46, v46, v53
	v_or_b32_e32 v46, v46, v61
.LBB0_5:                                ; %if.end.i
	s_or_b64 exec, exec, s[0:1]
	v_sub_f32_e32 v73, v28, v70
	v_sub_f32_e32 v74, v22, v71
	v_sub_f32_e32 v63, v18, v72
	v_add_f32_e32 v51, v74, v73
	v_add_f32_e32 v51, v63, v51
	v_mul_f32_e32 v69, 0x3eaaaaab, v51
	v_cmp_gt_f32_e32 vcc, 0, v69
	v_cndmask_b32_e64 v51, v69, -v69, vcc
	v_add_f32_e32 v52, -2.0, v51
	v_cmp_gt_f32_e64 s[0:1], 0, v52
	v_add_f32_e32 v53, 0xc1000000, v51
	v_cndmask_b32_e64 v52, v52, -v52, s[0:1]
	v_cmp_gt_f32_e64 s[0:1], 0, v53
	v_cndmask_b32_e64 v53, v53, -v53, s[0:1]
	v_min_legacy_f32_e32 v52, v52, v53
	v_mul_f32_e32 v53, v52, v52
	v_add_f32_e32 v52, 0xc0a00000, v51
	v_cmp_gt_f32_e64 s[0:1], 0, v52
	v_add_f32_e32 v54, 0xc1880000, v51
	v_cndmask_b32_e64 v52, v52, -v52, s[0:1]
	v_cmp_gt_f32_e64 s[0:1], 0, v54
	v_cndmask_b32_e64 v54, v54, -v54, s[0:1]
	v_min_legacy_f32_e32 v52, v52, v54
	v_mul_f32_e32 v54, v52, v52
	v_add_f32_e32 v52, 0xc1100000, v51
	v_cmp_gt_f32_e64 s[0:1], 0, v52
	v_add_f32_e32 v61, 0xc1e80000, v51
	v_cndmask_b32_e64 v52, v52, -v52, s[0:1]
	v_cmp_gt_f32_e64 s[0:1], 0, v61
	v_cndmask_b32_e64 v61, v61, -v61, s[0:1]
	v_min_legacy_f32_e32 v52, v52, v61
	v_mul_f32_e32 v61, v52, v52
	v_add_f32_e32 v52, 0xc1500000, v51
	v_cmp_gt_f32_e64 s[0:1], 0, v52
	v_add_f32_e32 v62, 0xc2280000, v51
	v_cndmask_b32_e64 v52, v52, -v52, s[0:1]
	v_cmp_gt_f32_e64 s[0:1], 0, v62
	v_cndmask_b32_e64 v62, v62, -v62, s[0:1]
	v_min_legacy_f32_e32 v52, v52, v62
	v_mul_f32_e32 v62, v52, v52
	v_add_f32_e32 v52, 0xc1900000, v51
	v_cmp_gt_f32_e64 s[0:1], 0, v52
	v_add_f32_e32 v64, 0xc2700000, v51
	v_cndmask_b32_e64 v52, v52, -v52, s[0:1]
	v_cmp_gt_f32_e64 s[0:1], 0, v64
	v_cndmask_b32_e64 v64, v64, -v64, s[0:1]
	v_min_legacy_f32_e32 v52, v52, v64
	v_mul_f32_e32 v64, v52, v52
	v_add_f32_e32 v52, 0xc1c00000, v51
	v_cmp_gt_f32_e64 s[0:1], 0, v52
	v_add_f32_e32 v65, 0xc2a00000, v51
	v_cndmask_b32_e64 v52, v52, -v52, s[0:1]
	v_cmp_gt_f32_e64 s[0:1], 0, v65
	v_cndmask_b32_e64 v65, v65, -v65, s[0:1]
	v_min_legacy_f32_e32 v52, v52, v65
	v_mul_f32_e32 v65, v52, v52
	v_add_f32_e32 v52, 0xc2040000, v51
	v_cmp_gt_f32_e64 s[0:1], 0, v52
	v_add_f32_e32 v75, 0xc2d40000, v51
	v_cndmask_b32_e64 v52, v52, -v52, s[0:1]
	v_cmp_gt_f32_e64 s[0:1], 0, v75
	v_cndmask_b32_e64 v75, v75, -v75, s[0:1]
	v_min_legacy_f32_e32 v52, v52, v75
	v_mul_f32_e32 v75, v52, v52
	v_add_f32_e32 v52, 0xc23c0000, v51
	v_cmp_gt_f32_e64 s[0:1], 0, v52
	v_add_f32_e32 v76, 0xc3370000, v51
	v_cndmask_b32_e64 v52, v52, -v52, s[0:1]
	v_cmp_gt_f32_e64 s[0:1], 0, v76
	v_cndmask_b32_e64 v76, v76, -v76, s[0:1]
	v_min_legacy_f32_e32 v52, v52, v76
	v_sub_f32_e32 v80, v29, v70
	v_sub_f32_e32 v81, v23, v71
	v_mul_f32_e32 v76, v52, v52
	v_sub_f32_e32 v78, v19, v72
	v_add_f32_e32 v52, v81, v80
	v_add_f32_e32 v52, v78, v52
	v_mul_f32_e32 v79, 0x3eaaaaab, v52
	v_cmp_gt_f32_e64 s[0:1], 0, v79
	v_cndmask_b32_e64 v52, v79, -v79, s[0:1]
	v_add_f32_e32 v77, -2.0, v52
	v_cmp_gt_f32_e64 s[2:3], 0, v77
	v_add_f32_e32 v82, 0xc1000000, v52
	v_cndmask_b32_e64 v77, v77, -v77, s[2:3]
	v_cmp_gt_f32_e64 s[2:3], 0, v82
	v_cndmask_b32_e64 v82, v82, -v82, s[2:3]
	v_min_legacy_f32_e32 v77, v77, v82
	v_mul_f32_e32 v77, v77, v77
	v_add_f32_e32 v77, v77, v53
	v_add_f32_e32 v53, 0xc0a00000, v52
	v_cmp_gt_f32_e64 s[2:3], 0, v53
	v_add_f32_e32 v82, 0xc1880000, v52
	v_cndmask_b32_e64 v53, v53, -v53, s[2:3]
	v_cmp_gt_f32_e64 s[2:3], 0, v82
	v_cndmask_b32_e64 v82, v82, -v82, s[2:3]
	v_min_legacy_f32_e32 v53, v53, v82
	v_mul_f32_e32 v53, v53, v53
	v_add_f32_e32 v91, v53, v54
	v_add_f32_e32 v53, 0xc1100000, v52
	v_cmp_gt_f32_e64 s[2:3], 0, v53
	v_add_f32_e32 v54, 0xc1e80000, v52
	v_cndmask_b32_e64 v53, v53, -v53, s[2:3]
	v_cmp_gt_f32_e64 s[2:3], 0, v54
	v_cndmask_b32_e64 v54, v54, -v54, s[2:3]
	v_min_legacy_f32_e32 v53, v53, v54
	v_mul_f32_e32 v53, v53, v53
	v_add_f32_e32 v92, v53, v61
	v_add_f32_e32 v53, 0xc1500000, v52
	v_cmp_gt_f32_e64 s[2:3], 0, v53
	v_add_f32_e32 v54, 0xc2280000, v52
	v_cndmask_b32_e64 v53, v53, -v53, s[2:3]
	v_cmp_gt_f32_e64 s[2:3], 0, v54
	v_cndmask_b32_e64 v54, v54, -v54, s[2:3]
	v_min_legacy_f32_e32 v53, v53, v54
	v_mul_f32_e32 v53, v53, v53
	v_add_f32_e32 v62, v53, v62
	v_add_f32_e32 v53, 0xc1900000, v52
	v_cmp_gt_f32_e64 s[2:3], 0, v53
	v_add_f32_e32 v54, 0xc2700000, v52
	v_cndmask_b32_e64 v53, v53, -v53, s[2:3]
	v_cmp_gt_f32_e64 s[2:3], 0, v54
	v_cndmask_b32_e64 v54, v54, -v54, s[2:3]
	v_min_legacy_f32_e32 v53, v53, v54
	v_mul_f32_e32 v53, v53, v53
	v_add_f32_e32 v64, v53, v64
	v_add_f32_e32 v53, 0xc1c00000, v52
	v_cmp_gt_f32_e64 s[2:3], 0, v53
	v_add_f32_e32 v54, 0xc2a00000, v52
	v_cndmask_b32_e64 v53, v53, -v53, s[2:3]
	v_cmp_gt_f32_e64 s[2:3], 0, v54
	v_cndmask_b32_e64 v54, v54, -v54, s[2:3]
	v_min_legacy_f32_e32 v53, v53, v54
	v_mul_f32_e32 v53, v53, v53
	v_add_f32_e32 v65, v53, v65
	v_add_f32_e32 v53, 0xc2040000, v52
	v_cmp_gt_f32_e64 s[2:3], 0, v53
	v_add_f32_e32 v54, 0xc2d40000, v52
	v_cndmask_b32_e64 v53, v53, -v53, s[2:3]
	v_cmp_gt_f32_e64 s[2:3], 0, v54
	v_cndmask_b32_e64 v54, v54, -v54, s[2:3]
	v_min_legacy_f32_e32 v53, v53, v54
	v_mul_f32_e32 v53, v53, v53
	v_add_f32_e32 v75, v53, v75
	v_add_f32_e32 v53, 0xc23c0000, v52
	v_cmp_gt_f32_e64 s[2:3], 0, v53
	v_add_f32_e32 v54, 0xc3370000, v52
	v_cndmask_b32_e64 v53, v53, -v53, s[2:3]
	v_cmp_gt_f32_e64 s[2:3], 0, v54
	v_cndmask_b32_e64 v54, v54, -v54, s[2:3]
	v_min_legacy_f32_e32 v53, v53, v54
	v_cndmask_b32_e64 v93, v70, v66, s[14:15]
	v_cndmask_b32_e64 v94, v71, v67, s[14:15]
	v_mul_f32_e32 v53, v53, v53
	v_cndmask_b32_e64 v95, v72, v68, s[14:15]
	v_sub_f32_e32 v84, v32, v93
	v_sub_f32_e32 v85, v25, v94
	v_add_f32_e32 v76, v53, v76
	v_sub_f32_e32 v82, v20, v95
	v_add_f32_e32 v53, v85, v84
	v_add_f32_e32 v53, v82, v53
	v_mul_f32_e32 v83, 0x3eaaaaab, v53
	v_cmp_gt_f32_e64 s[2:3], 0, v83
	v_cndmask_b32_e64 v53, v83, -v83, s[2:3]
	v_add_f32_e32 v54, -2.0, v53
	v_cmp_gt_f32_e64 s[4:5], 0, v54
	v_add_f32_e32 v61, 0xc1000000, v53
	v_cndmask_b32_e64 v54, v54, -v54, s[4:5]
	v_cmp_gt_f32_e64 s[4:5], 0, v61
	v_add_f32_e32 v86, 0xc0a00000, v53
	v_cndmask_b32_e64 v61, v61, -v61, s[4:5]
	v_cmp_gt_f32_e64 s[4:5], 0, v86
	v_add_f32_e32 v87, 0xc1880000, v53
	v_cndmask_b32_e64 v86, v86, -v86, s[4:5]
	v_cmp_gt_f32_e64 s[4:5], 0, v87
	v_min_legacy_f32_e32 v54, v54, v61
	v_cndmask_b32_e64 v87, v87, -v87, s[4:5]
	v_mul_f32_e32 v54, v54, v54
	v_cndmask_b32_e64 v61, v77, 0, s[14:15]
	v_min_legacy_f32_e32 v86, v86, v87
	v_add_f32_e32 v61, v54, v61
	v_cndmask_b32_e64 v54, v91, 0, s[14:15]
	v_mul_f32_e32 v86, v86, v86
	v_add_f32_e32 v87, v86, v54
	v_add_f32_e32 v86, 0xc1100000, v53
	v_cmp_gt_f32_e64 s[4:5], 0, v86
	v_add_f32_e32 v88, 0xc1e80000, v53
	v_cndmask_b32_e64 v86, v86, -v86, s[4:5]
	v_cmp_gt_f32_e64 s[4:5], 0, v88
	v_cndmask_b32_e64 v88, v88, -v88, s[4:5]
	v_min_legacy_f32_e32 v86, v86, v88
	v_cndmask_b32_e64 v54, v92, 0, s[14:15]
	v_mul_f32_e32 v86, v86, v86
	v_add_f32_e32 v88, v86, v54
	v_add_f32_e32 v86, 0xc1500000, v53
	v_cmp_gt_f32_e64 s[4:5], 0, v86
	v_add_f32_e32 v89, 0xc2280000, v53
	v_cndmask_b32_e64 v86, v86, -v86, s[4:5]
	v_cmp_gt_f32_e64 s[4:5], 0, v89
	v_cndmask_b32_e64 v89, v89, -v89, s[4:5]
	v_min_legacy_f32_e32 v86, v86, v89
	v_cndmask_b32_e64 v54, v62, 0, s[14:15]
	v_mul_f32_e32 v86, v86, v86
	v_add_f32_e32 v89, v86, v54
	v_add_f32_e32 v86, 0xc1900000, v53
	v_cmp_gt_f32_e64 s[4:5], 0, v86
	v_add_f32_e32 v90, 0xc2700000, v53
	v_cndmask_b32_e64 v86, v86, -v86, s[4:5]
	v_cmp_gt_f32_e64 s[4:5], 0, v90
	v_cndmask_b32_e64 v90, v90, -v90, s[4:5]
	v_min_legacy_f32_e32 v86, v86, v90
	v_cndmask_b32_e64 v54, v64, 0, s[14:15]
	v_mul_f32_e32 v86, v86, v86
	v_add_f32_e32 v90, v86, v54
	v_add_f32_e32 v86, 0xc1c00000, v53
	v_cmp_gt_f32_e64 s[4:5], 0, v86
	v_add_f32_e32 v96, 0xc2a00000, v53
	v_cndmask_b32_e64 v86, v86, -v86, s[4:5]
	v_cmp_gt_f32_e64 s[4:5], 0, v96
	v_cndmask_b32_e64 v96, v96, -v96, s[4:5]
	v_min_legacy_f32_e32 v86, v86, v96
	v_cndmask_b32_e64 v54, v65, 0, s[14:15]
	v_mul_f32_e32 v86, v86, v86
	v_add_f32_e32 v96, v86, v54
	v_add_f32_e32 v86, 0xc2040000, v53
	v_cmp_gt_f32_e64 s[4:5], 0, v86
	v_add_f32_e32 v97, 0xc2d40000, v53
	v_cndmask_b32_e64 v86, v86, -v86, s[4:5]
	v_cmp_gt_f32_e64 s[4:5], 0, v97
	v_cndmask_b32_e64 v97, v97, -v97, s[4:5]
	v_min_legacy_f32_e32 v86, v86, v97
	v_cndmask_b32_e64 v54, v75, 0, s[14:15]
	v_mul_f32_e32 v86, v86, v86
	v_add_f32_e32 v97, v86, v54
	v_add_f32_e32 v86, 0xc23c0000, v53
	v_cmp_gt_f32_e64 s[4:5], 0, v86
	v_add_f32_e32 v98, 0xc3370000, v53
	v_cndmask_b32_e64 v86, v86, -v86, s[4:5]
	v_cmp_gt_f32_e64 s[4:5], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[4:5]
	v_min_legacy_f32_e32 v86, v86, v98
	v_cndmask_b32_e64 v54, v76, 0, s[14:15]
	v_mul_f32_e32 v86, v86, v86
	v_sub_f32_e32 v106, v34, v93
	v_sub_f32_e32 v107, v27, v94
	v_add_f32_e32 v98, v86, v54
	v_sub_f32_e32 v104, v21, v95
	v_add_f32_e32 v54, v107, v106
	v_add_f32_e32 v54, v104, v54
	v_mul_f32_e32 v105, 0x3eaaaaab, v54
	v_cmp_gt_f32_e64 s[4:5], 0, v105
	v_cndmask_b32_e64 v54, v105, -v105, s[4:5]
	v_add_f32_e32 v86, -2.0, v54
	v_cmp_gt_f32_e64 s[6:7], 0, v86
	v_add_f32_e32 v99, 0xc1000000, v54
	v_cndmask_b32_e64 v86, v86, -v86, s[6:7]
	v_cmp_gt_f32_e64 s[6:7], 0, v99
	v_cndmask_b32_e64 v99, v99, -v99, s[6:7]
	v_min_legacy_f32_e32 v86, v86, v99
	v_mul_f32_e32 v86, v86, v86
	v_add_f32_e32 v86, v86, v61
	v_add_f32_e32 v61, 0xc0a00000, v54
	v_cmp_gt_f32_e64 s[6:7], 0, v61
	v_add_f32_e32 v99, 0xc1880000, v54
	v_cndmask_b32_e64 v61, v61, -v61, s[6:7]
	v_cmp_gt_f32_e64 s[6:7], 0, v99
	v_cndmask_b32_e64 v99, v99, -v99, s[6:7]
	v_min_legacy_f32_e32 v61, v61, v99
	v_mul_f32_e32 v61, v61, v61
	v_add_f32_e32 v87, v61, v87
	v_add_f32_e32 v61, 0xc1100000, v54
	v_cmp_gt_f32_e64 s[6:7], 0, v61
	v_add_f32_e32 v99, 0xc1e80000, v54
	v_cndmask_b32_e64 v61, v61, -v61, s[6:7]
	v_cmp_gt_f32_e64 s[6:7], 0, v99
	v_cndmask_b32_e64 v99, v99, -v99, s[6:7]
	v_min_legacy_f32_e32 v61, v61, v99
	v_mul_f32_e32 v61, v61, v61
	v_add_f32_e32 v88, v61, v88
	v_add_f32_e32 v61, 0xc1500000, v54
	v_cmp_gt_f32_e64 s[6:7], 0, v61
	v_add_f32_e32 v99, 0xc2280000, v54
	v_cndmask_b32_e64 v61, v61, -v61, s[6:7]
	v_cmp_gt_f32_e64 s[6:7], 0, v99
	v_cndmask_b32_e64 v99, v99, -v99, s[6:7]
	v_min_legacy_f32_e32 v61, v61, v99
	v_mul_f32_e32 v61, v61, v61
	v_add_f32_e32 v89, v61, v89
	v_add_f32_e32 v61, 0xc1900000, v54
	v_cmp_gt_f32_e64 s[6:7], 0, v61
	v_add_f32_e32 v99, 0xc2700000, v54
	v_cndmask_b32_e64 v61, v61, -v61, s[6:7]
	v_cmp_gt_f32_e64 s[6:7], 0, v99
	v_cndmask_b32_e64 v99, v99, -v99, s[6:7]
	v_min_legacy_f32_e32 v61, v61, v99
	v_mul_f32_e32 v61, v61, v61
	v_add_f32_e32 v90, v61, v90
	v_add_f32_e32 v61, 0xc1c00000, v54
	v_cmp_gt_f32_e64 s[6:7], 0, v61
	v_add_f32_e32 v99, 0xc2a00000, v54
	v_cndmask_b32_e64 v61, v61, -v61, s[6:7]
	v_cmp_gt_f32_e64 s[6:7], 0, v99
	v_cndmask_b32_e64 v99, v99, -v99, s[6:7]
	v_min_legacy_f32_e32 v61, v61, v99
	v_mul_f32_e32 v61, v61, v61
	v_add_f32_e32 v102, v61, v96
	v_add_f32_e32 v61, 0xc2040000, v54
	v_cmp_gt_f32_e64 s[6:7], 0, v61
	v_add_f32_e32 v96, 0xc2d40000, v54
	v_cndmask_b32_e64 v61, v61, -v61, s[6:7]
	v_cmp_gt_f32_e64 s[6:7], 0, v96
	v_cndmask_b32_e64 v96, v96, -v96, s[6:7]
	v_min_legacy_f32_e32 v61, v61, v96
	v_mul_f32_e32 v61, v61, v61
	v_add_f32_e32 v103, v61, v97
	v_add_f32_e32 v61, 0xc23c0000, v54
	v_cmp_gt_f32_e64 s[6:7], 0, v61
	v_add_f32_e32 v96, 0xc3370000, v54
	v_cndmask_b32_e64 v61, v61, -v61, s[6:7]
	v_cmp_gt_f32_e64 s[6:7], 0, v96
	v_cndmask_b32_e64 v96, v96, -v96, s[6:7]
	v_min_legacy_f32_e32 v61, v61, v96
	v_mul_f32_e32 v61, v61, v61
	v_sub_f32_e32 v110, v36, v70
	v_sub_f32_e32 v111, v30, v71
	v_add_f32_e32 v96, v61, v98
	v_sub_f32_e32 v108, v24, v72
	v_add_f32_e32 v61, v111, v110
	v_add_f32_e32 v61, v108, v61
	v_mul_f32_e32 v109, 0x3eaaaaab, v61
	v_cmp_gt_f32_e64 s[6:7], 0, v109
	v_cndmask_b32_e64 v61, v109, -v109, s[6:7]
	v_add_f32_e32 v97, -2.0, v61
	v_cmp_gt_f32_e64 s[8:9], 0, v97
	v_add_f32_e32 v98, 0xc1000000, v61
	v_cndmask_b32_e64 v97, v97, -v97, s[8:9]
	v_cmp_gt_f32_e64 s[8:9], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[8:9]
	v_min_legacy_f32_e32 v97, v97, v98
	v_cndmask_b32_e64 v77, v86, v77, s[14:15]
	v_mul_f32_e32 v97, v97, v97
	v_add_f32_e32 v77, v97, v77
	v_add_f32_e32 v97, 0xc0a00000, v61
	v_cmp_gt_f32_e64 s[8:9], 0, v97
	v_add_f32_e32 v98, 0xc1880000, v61
	v_cndmask_b32_e64 v97, v97, -v97, s[8:9]
	v_cmp_gt_f32_e64 s[8:9], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[8:9]
	v_min_legacy_f32_e32 v97, v97, v98
	v_cndmask_b32_e64 v91, v87, v91, s[14:15]
	v_mul_f32_e32 v97, v97, v97
	v_add_f32_e32 v91, v97, v91
	v_add_f32_e32 v97, 0xc1100000, v61
	v_cmp_gt_f32_e64 s[8:9], 0, v97
	v_add_f32_e32 v98, 0xc1e80000, v61
	v_cndmask_b32_e64 v97, v97, -v97, s[8:9]
	v_cmp_gt_f32_e64 s[8:9], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[8:9]
	v_min_legacy_f32_e32 v97, v97, v98
	v_cndmask_b32_e64 v92, v88, v92, s[14:15]
	v_mul_f32_e32 v97, v97, v97
	v_add_f32_e32 v92, v97, v92
	v_add_f32_e32 v97, 0xc1500000, v61
	v_cmp_gt_f32_e64 s[8:9], 0, v97
	v_add_f32_e32 v98, 0xc2280000, v61
	v_cndmask_b32_e64 v97, v97, -v97, s[8:9]
	v_cmp_gt_f32_e64 s[8:9], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[8:9]
	v_min_legacy_f32_e32 v97, v97, v98
	v_cndmask_b32_e64 v62, v89, v62, s[14:15]
	v_mul_f32_e32 v97, v97, v97
	v_add_f32_e32 v97, v97, v62
	v_add_f32_e32 v62, 0xc1900000, v61
	v_cmp_gt_f32_e64 s[8:9], 0, v62
	v_add_f32_e32 v98, 0xc2700000, v61
	v_cndmask_b32_e64 v62, v62, -v62, s[8:9]
	v_cmp_gt_f32_e64 s[8:9], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[8:9]
	v_min_legacy_f32_e32 v62, v62, v98
	v_cndmask_b32_e64 v64, v90, v64, s[14:15]
	v_mul_f32_e32 v62, v62, v62
	v_add_f32_e32 v64, v62, v64
	v_add_f32_e32 v62, 0xc1c00000, v61
	v_cmp_gt_f32_e64 s[8:9], 0, v62
	v_add_f32_e32 v98, 0xc2a00000, v61
	v_cndmask_b32_e64 v62, v62, -v62, s[8:9]
	v_cmp_gt_f32_e64 s[8:9], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[8:9]
	v_min_legacy_f32_e32 v62, v62, v98
	v_cndmask_b32_e64 v65, v102, v65, s[14:15]
	v_mul_f32_e32 v62, v62, v62
	v_add_f32_e32 v65, v62, v65
	v_add_f32_e32 v62, 0xc2040000, v61
	v_cmp_gt_f32_e64 s[8:9], 0, v62
	v_add_f32_e32 v98, 0xc2d40000, v61
	v_cndmask_b32_e64 v62, v62, -v62, s[8:9]
	v_cmp_gt_f32_e64 s[8:9], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[8:9]
	v_min_legacy_f32_e32 v62, v62, v98
	v_cndmask_b32_e64 v75, v103, v75, s[14:15]
	v_mul_f32_e32 v62, v62, v62
	v_add_f32_e32 v75, v62, v75
	v_add_f32_e32 v62, 0xc23c0000, v61
	v_cmp_gt_f32_e64 s[8:9], 0, v62
	v_add_f32_e32 v98, 0xc3370000, v61
	v_cndmask_b32_e64 v62, v62, -v62, s[8:9]
	v_cmp_gt_f32_e64 s[8:9], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[8:9]
	v_min_legacy_f32_e32 v62, v62, v98
	v_cndmask_b32_e64 v76, v96, v76, s[14:15]
	v_mul_f32_e32 v62, v62, v62
	v_sub_f32_e32 v115, v37, v70
	v_sub_f32_e32 v116, v31, v71
	v_add_f32_e32 v76, v62, v76
	v_sub_f32_e32 v112, v26, v72
	v_add_f32_e32 v62, v116, v115
	v_add_f32_e32 v62, v112, v62
	v_mul_f32_e32 v113, 0x3eaaaaab, v62
	v_cmp_gt_f32_e64 s[8:9], 0, v113
	v_cndmask_b32_e64 v62, v113, -v113, s[8:9]
	v_add_f32_e32 v98, -2.0, v62
	v_cmp_gt_f32_e64 s[10:11], 0, v98
	v_add_f32_e32 v99, 0xc1000000, v62
	v_cndmask_b32_e64 v98, v98, -v98, s[10:11]
	v_cmp_gt_f32_e64 s[10:11], 0, v99
	v_cndmask_b32_e64 v99, v99, -v99, s[10:11]
	v_min_legacy_f32_e32 v98, v98, v99
	v_mul_f32_e32 v98, v98, v98
	v_add_f32_e32 v114, v98, v77
	v_add_f32_e32 v77, 0xc0a00000, v62
	v_cmp_gt_f32_e64 s[10:11], 0, v77
	v_add_f32_e32 v98, 0xc1880000, v62
	v_cndmask_b32_e64 v77, v77, -v77, s[10:11]
	v_cmp_gt_f32_e64 s[10:11], 0, v98
	v_cndmask_b32_e64 v98, v98, -v98, s[10:11]
	v_min_legacy_f32_e32 v77, v77, v98
	v_mul_f32_e32 v77, v77, v77
	v_add_f32_e32 v126, v77, v91
	v_add_f32_e32 v77, 0xc1100000, v62
	v_cmp_gt_f32_e64 s[10:11], 0, v77
	v_add_f32_e32 v91, 0xc1e80000, v62
	v_cndmask_b32_e64 v77, v77, -v77, s[10:11]
	v_cmp_gt_f32_e64 s[10:11], 0, v91
	v_cndmask_b32_e64 v91, v91, -v91, s[10:11]
	v_min_legacy_f32_e32 v77, v77, v91
	v_mul_f32_e32 v77, v77, v77
	v_add_f32_e32 v125, v77, v92
	v_add_f32_e32 v77, 0xc1500000, v62
	v_cmp_gt_f32_e64 s[10:11], 0, v77
	v_add_f32_e32 v91, 0xc2280000, v62
	v_cndmask_b32_e64 v77, v77, -v77, s[10:11]
	v_cmp_gt_f32_e64 s[10:11], 0, v91
	v_cndmask_b32_e64 v91, v91, -v91, s[10:11]
	v_min_legacy_f32_e32 v77, v77, v91
	v_mul_f32_e32 v77, v77, v77
	v_add_f32_e32 v124, v77, v97
	v_add_f32_e32 v77, 0xc1900000, v62
	v_cmp_gt_f32_e64 s[10:11], 0, v77
	v_add_f32_e32 v91, 0xc2700000, v62
	v_cndmask_b32_e64 v77, v77, -v77, s[10:11]
	v_cmp_gt_f32_e64 s[10:11], 0, v91
	v_cndmask_b32_e64 v91, v91, -v91, s[10:11]
	v_min_legacy_f32_e32 v77, v77, v91
	v_mul_f32_e32 v77, v77, v77
	v_add_f32_e32 v123, v77, v64
	v_add_f32_e32 v64, 0xc1c00000, v62
	v_cmp_gt_f32_e64 s[10:11], 0, v64
	v_add_f32_e32 v77, 0xc2a00000, v62
	v_cndmask_b32_e64 v64, v64, -v64, s[10:11]
	v_cmp_gt_f32_e64 s[10:11], 0, v77
	v_cndmask_b32_e64 v77, v77, -v77, s[10:11]
	v_min_legacy_f32_e32 v64, v64, v77
	v_mul_f32_e32 v64, v64, v64
	v_add_f32_e32 v122, v64, v65
	v_add_f32_e32 v64, 0xc2040000, v62
	v_cmp_gt_f32_e64 s[10:11], 0, v64
	v_add_f32_e32 v65, 0xc2d40000, v62
	v_cndmask_b32_e64 v64, v64, -v64, s[10:11]
	v_cmp_gt_f32_e64 s[10:11], 0, v65
	v_cndmask_b32_e64 v65, v65, -v65, s[10:11]
	v_min_legacy_f32_e32 v64, v64, v65
	v_mul_f32_e32 v64, v64, v64
	v_add_f32_e32 v119, v64, v75
	v_add_f32_e32 v64, 0xc23c0000, v62
	v_cmp_gt_f32_e64 s[10:11], 0, v64
	v_add_f32_e32 v65, 0xc3370000, v62
	v_cndmask_b32_e64 v64, v64, -v64, s[10:11]
	v_cmp_gt_f32_e64 s[10:11], 0, v65
	v_cndmask_b32_e64 v65, v65, -v65, s[10:11]
	v_min_legacy_f32_e32 v64, v64, v65
	v_mul_f32_e32 v64, v64, v64
	v_sub_f32_e32 v120, v39, v93
	v_sub_f32_e32 v121, v33, v94
	v_add_f32_e32 v76, v64, v76
	v_sub_f32_e32 v117, v12, v95
	v_add_f32_e32 v64, v121, v120
	v_add_f32_e32 v64, v117, v64
	v_mul_f32_e32 v118, 0x3eaaaaab, v64
	v_cmp_gt_f32_e64 s[10:11], 0, v118
	v_cndmask_b32_e64 v64, v118, -v118, s[10:11]
	v_add_f32_e32 v65, 0xc23c0000, v64
	v_cmp_gt_f32_e64 s[12:13], 0, v65
	v_add_f32_e32 v75, 0xc3370000, v64
	v_cndmask_b32_e64 v65, v65, -v65, s[12:13]
	v_cmp_gt_f32_e64 s[12:13], 0, v75
	v_cndmask_b32_e64 v75, v75, -v75, s[12:13]
	v_min_legacy_f32_e32 v65, v65, v75
	v_cndmask_b32_e64 v75, v76, v96, s[14:15]
	v_mul_f32_e32 v65, v65, v65
	v_sub_f32_e32 v99, v41, v93
	v_sub_f32_e32 v100, v35, v94
	v_add_f32_e32 v75, v65, v75
	v_sub_f32_e32 v97, v8, v95
	v_add_f32_e32 v65, v100, v99
	v_add_f32_e32 v65, v97, v65
	v_mul_f32_e32 v98, 0x3eaaaaab, v65
	v_cmp_gt_f32_e64 s[12:13], 0, v98
	v_cndmask_b32_e64 v65, v98, -v98, s[12:13]
	v_add_f32_e32 v77, 0xc23c0000, v65
	v_cmp_gt_f32_e64 s[18:19], 0, v77
	v_add_f32_e32 v91, 0xc3370000, v65
	v_cndmask_b32_e64 v77, v77, -v77, s[18:19]
	v_cmp_gt_f32_e64 s[18:19], 0, v91
	v_cndmask_b32_e64 v91, v91, -v91, s[18:19]
	v_min_legacy_f32_e32 v77, v77, v91
	v_mul_f32_e32 v77, v77, v77
	v_add_f32_e32 v127, v77, v75
	s_mov_b32 s46, 0
	v_mov_b32_e32 v91, v119
	v_mov_b32_e32 v92, v122
	v_mov_b32_e32 v93, v123
	v_mov_b32_e32 v94, v124
	v_mov_b32_e32 v95, v125
	v_mov_b32_e32 v96, v126
	v_mov_b32_e32 v101, v114
	v_mov_b32_e32 v75, v127
	v_mov_b32_e32 v77, v76
	s_and_saveexec_b64 s[16:17], s[20:21]
	s_cbranch_execz .LBB0_7
; %bb.6:                                ; %for.body312.i.7.else
	v_mov_b32_e32 v76, 0
	v_mov_b32_e32 v91, 0
	v_mov_b32_e32 v92, 0
	v_mov_b32_e32 v93, 0
	v_mov_b32_e32 v94, 0
	v_mov_b32_e32 v95, 0
	v_mov_b32_e32 v96, 0
	v_mov_b32_e32 v101, 0
	v_mov_b32_e32 v72, v68
	v_mov_b32_e32 v71, v67
	v_mov_b32_e32 v70, v66
	v_mov_b32_e32 v75, 0
	v_mov_b32_e32 v77, v127
.LBB0_7:                                ; %for.body312.i.7.cont
	s_or_b64 exec, exec, s[16:17]
	v_mul_f32_e32 v73, v73, v73
	v_mul_f32_e32 v74, v74, v74
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v63, v63, v63
	v_add_f32_e32 v63, v63, v73
	v_mul_f32_e32 v73, 0x40400000, v69
	v_mul_f32_e32 v69, v69, v73
	v_sub_f32_e32 v63, v63, v69
	v_mul_f32_e32 v69, v80, v80
	v_mul_f32_e32 v73, v81, v81
	v_add_f32_e32 v69, v73, v69
	v_mul_f32_e32 v73, v78, v78
	v_add_f32_e32 v69, v73, v69
	v_mul_f32_e32 v73, 0x40400000, v79
	v_mul_f32_e32 v73, v79, v73
	v_sub_f32_e32 v69, v69, v73
	v_mul_f32_e32 v73, v84, v84
	v_mul_f32_e32 v74, v85, v85
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, v82, v82
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, 0x40400000, v83
	v_mul_f32_e32 v74, v83, v74
	v_add_f32_e32 v69, v63, v69
	v_sub_f32_e32 v73, v73, v74
	v_add_f32_e32 v69, v69, v73
	v_mul_f32_e32 v73, v106, v106
	v_mul_f32_e32 v74, v107, v107
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, v104, v104
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, 0x40400000, v105
	v_mul_f32_e32 v74, v105, v74
	v_sub_f32_e32 v73, v73, v74
	v_add_f32_e32 v69, v73, v69
	v_mul_f32_e32 v73, v110, v110
	v_mul_f32_e32 v74, v111, v111
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, v108, v108
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, 0x40400000, v109
	v_mul_f32_e32 v74, v109, v74
	v_sub_f32_e32 v73, v73, v74
	v_add_f32_e32 v69, v73, v69
	v_mul_f32_e32 v73, v115, v115
	v_mul_f32_e32 v74, v116, v116
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, v112, v112
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, 0x40400000, v113
	v_mul_f32_e32 v74, v113, v74
	v_sub_f32_e32 v73, v73, v74
	v_add_f32_e32 v69, v73, v69
	v_add_f32_e32 v73, -2.0, v64
	v_cmp_gt_f32_e64 s[20:21], 0, v73
	v_add_f32_e32 v74, 0xc1000000, v64
	v_cndmask_b32_e64 v73, v73, -v73, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v74
	v_add_f32_e32 v78, 0xc0a00000, v64
	v_cndmask_b32_e64 v74, v74, -v74, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v78
	v_add_f32_e32 v79, 0xc1880000, v64
	v_cndmask_b32_e64 v78, v78, -v78, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v79
	v_cndmask_b32_e64 v79, v79, -v79, s[20:21]
	v_min_legacy_f32_e32 v78, v78, v79
	v_add_f32_e32 v79, 0xc1100000, v64
	v_cmp_gt_f32_e64 s[20:21], 0, v79
	v_add_f32_e32 v80, 0xc1e80000, v64
	v_cndmask_b32_e64 v79, v79, -v79, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v80
	v_cndmask_b32_e64 v80, v80, -v80, s[20:21]
	v_min_legacy_f32_e32 v79, v79, v80
	v_add_f32_e32 v80, 0xc1500000, v64
	v_cmp_gt_f32_e64 s[20:21], 0, v80
	v_add_f32_e32 v81, 0xc2280000, v64
	v_cndmask_b32_e64 v80, v80, -v80, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v81
	v_cndmask_b32_e64 v81, v81, -v81, s[20:21]
	v_min_legacy_f32_e32 v80, v80, v81
	v_add_f32_e32 v81, 0xc1900000, v64
	v_cmp_gt_f32_e64 s[20:21], 0, v81
	v_add_f32_e32 v82, 0xc2700000, v64
	v_cndmask_b32_e64 v81, v81, -v81, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v82
	v_cndmask_b32_e64 v82, v82, -v82, s[20:21]
	v_min_legacy_f32_e32 v81, v81, v82
	v_add_f32_e32 v82, 0xc1c00000, v64
	v_cmp_gt_f32_e64 s[20:21], 0, v82
	v_add_f32_e32 v83, 0xc2a00000, v64
	v_min_legacy_f32_e32 v73, v73, v74
	v_cndmask_b32_e64 v82, v82, -v82, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v83
	v_mul_f32_e32 v73, v73, v73
	v_cndmask_b32_e64 v74, v114, v86, s[14:15]
	v_cndmask_b32_e64 v83, v83, -v83, s[20:21]
	v_add_f32_e32 v73, v73, v74
	v_cndmask_b32_e64 v74, v126, v87, s[14:15]
	v_mul_f32_e32 v78, v78, v78
	v_min_legacy_f32_e32 v82, v82, v83
	v_add_f32_e32 v83, 0xc2040000, v64
	v_add_f32_e32 v74, v78, v74
	v_cndmask_b32_e64 v78, v125, v88, s[14:15]
	v_mul_f32_e32 v79, v79, v79
	v_cmp_gt_f32_e64 s[20:21], 0, v83
	v_add_f32_e32 v84, 0xc2d40000, v64
	v_add_f32_e32 v78, v79, v78
	v_cndmask_b32_e64 v79, v124, v89, s[14:15]
	v_mul_f32_e32 v80, v80, v80
	v_cndmask_b32_e64 v83, v83, -v83, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v84
	v_add_f32_e32 v79, v80, v79
	v_cndmask_b32_e64 v80, v123, v90, s[14:15]
	v_mul_f32_e32 v81, v81, v81
	v_cndmask_b32_e64 v84, v84, -v84, s[20:21]
	v_add_f32_e32 v80, v81, v80
	v_cndmask_b32_e64 v81, v122, v102, s[14:15]
	v_mul_f32_e32 v82, v82, v82
	v_min_legacy_f32_e32 v83, v83, v84
	v_add_f32_e32 v81, v82, v81
	v_cndmask_b32_e64 v82, v119, v103, s[14:15]
	v_mul_f32_e32 v83, v83, v83
	v_add_f32_e32 v82, v83, v82
	v_mul_f32_e32 v83, v120, v120
	v_mul_f32_e32 v84, v121, v121
	v_add_f32_e32 v83, v84, v83
	v_mul_f32_e32 v84, v117, v117
	v_add_f32_e32 v83, v84, v83
	v_mul_f32_e32 v84, 0x40400000, v118
	v_mul_f32_e32 v84, v118, v84
	v_sub_f32_e32 v83, v83, v84
	v_add_f32_e32 v69, v83, v69
	v_add_f32_e32 v83, -2.0, v65
	v_cmp_gt_f32_e64 s[20:21], 0, v83
	v_add_f32_e32 v84, 0xc1000000, v65
	v_cndmask_b32_e64 v83, v83, -v83, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v84
	v_cndmask_b32_e64 v84, v84, -v84, s[20:21]
	v_min_legacy_f32_e32 v83, v83, v84
	v_mul_f32_e32 v83, v83, v83
	v_add_f32_e32 v90, v83, v73
	v_add_f32_e32 v73, 0xc0a00000, v65
	v_cmp_gt_f32_e64 s[20:21], 0, v73
	v_add_f32_e32 v83, 0xc1880000, v65
	v_cndmask_b32_e64 v73, v73, -v73, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v83
	v_cndmask_b32_e64 v83, v83, -v83, s[20:21]
	v_min_legacy_f32_e32 v73, v73, v83
	v_mul_f32_e32 v73, v73, v73
	v_add_f32_e32 v89, v73, v74
	v_add_f32_e32 v73, 0xc1100000, v65
	v_cmp_gt_f32_e64 s[20:21], 0, v73
	v_add_f32_e32 v74, 0xc1e80000, v65
	v_cndmask_b32_e64 v73, v73, -v73, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v74
	v_cndmask_b32_e64 v74, v74, -v74, s[20:21]
	v_min_legacy_f32_e32 v73, v73, v74
	v_mul_f32_e32 v73, v73, v73
	v_add_f32_e32 v88, v73, v78
	v_add_f32_e32 v73, 0xc1500000, v65
	v_cmp_gt_f32_e64 s[20:21], 0, v73
	v_add_f32_e32 v74, 0xc2280000, v65
	v_cndmask_b32_e64 v73, v73, -v73, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v74
	v_cndmask_b32_e64 v74, v74, -v74, s[20:21]
	v_min_legacy_f32_e32 v73, v73, v74
	v_mul_f32_e32 v73, v73, v73
	v_add_f32_e32 v87, v73, v79
	v_add_f32_e32 v73, 0xc1900000, v65
	v_cmp_gt_f32_e64 s[20:21], 0, v73
	v_add_f32_e32 v74, 0xc2700000, v65
	v_cndmask_b32_e64 v73, v73, -v73, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v74
	v_cndmask_b32_e64 v74, v74, -v74, s[20:21]
	v_min_legacy_f32_e32 v73, v73, v74
	v_mul_f32_e32 v73, v73, v73
	v_add_f32_e32 v86, v73, v80
	v_add_f32_e32 v73, 0xc1c00000, v65
	v_cmp_gt_f32_e64 s[20:21], 0, v73
	v_add_f32_e32 v74, 0xc2a00000, v65
	v_cndmask_b32_e64 v73, v73, -v73, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v74
	v_cndmask_b32_e64 v74, v74, -v74, s[20:21]
	v_min_legacy_f32_e32 v73, v73, v74
	v_mul_f32_e32 v73, v73, v73
	v_add_f32_e32 v81, v73, v81
	v_add_f32_e32 v73, 0xc2040000, v65
	v_cmp_gt_f32_e64 s[20:21], 0, v73
	v_add_f32_e32 v74, 0xc2d40000, v65
	v_cndmask_b32_e64 v73, v73, -v73, s[20:21]
	v_cmp_gt_f32_e64 s[20:21], 0, v74
	v_cndmask_b32_e64 v74, v74, -v74, s[20:21]
	v_min_legacy_f32_e32 v73, v73, v74
	v_mul_f32_e32 v73, v73, v73
	v_add_f32_e32 v80, v73, v82
	v_mul_f32_e32 v73, 0x3fc00000, v28
	v_mul_f32_e32 v79, 0x3fc00000, v29
	v_mul_f32_e32 v84, -0.5, v29
	v_mul_f32_e32 v74, 0x3fc00000, v22
	v_sub_f32_e64 v79, -v73, v79
	v_mul_f32_e32 v82, 0x3fc00000, v23
	v_add_f32_e64 v73, -v73, v84
	v_mul_f32_e32 v84, -0.5, v23
	v_mul_f32_e32 v78, 0x3fc00000, v18
	v_sub_f32_e64 v82, -v74, v82
	v_mul_f32_e32 v83, 0x3fc00000, v19
	v_add_f32_e64 v74, -v74, v84
	v_mul_f32_e32 v84, -0.5, v19
	v_sub_f32_e64 v83, -v78, v83
	v_add_f32_e64 v78, -v78, v84
	v_mul_f32_e32 v84, 0x3fc00000, v32
	v_sub_f32_e32 v79, v79, v84
	v_mul_f32_e32 v84, 0x3fc00000, v25
	v_sub_f32_e32 v82, v82, v84
	v_mul_f32_e32 v84, 0x3fc00000, v20
	v_sub_f32_e32 v83, v83, v84
	v_mul_f32_e32 v84, 0.5, v32
	v_add_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, 0.5, v25
	v_add_f32_e32 v74, v74, v84
	v_mul_f32_e32 v84, 0.5, v20
	v_add_f32_e32 v78, v78, v84
	v_mul_f32_e32 v84, 0x3fc00000, v34
	v_sub_f32_e32 v79, v79, v84
	v_mul_f32_e32 v85, 0x3fc00000, v27
	v_add_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, -0.5, v36
	v_sub_f32_e32 v82, v82, v85
	v_mul_f32_e32 v102, 0x3fc00000, v21
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v84, -0.5, v30
	v_sub_f32_e32 v83, v83, v102
	v_add_f32_e32 v82, v82, v84
	v_mul_f32_e32 v84, -0.5, v24
	v_add_f32_e32 v83, v83, v84
	v_mul_f32_e32 v84, 0x3fc00000, v36
	v_add_f32_e32 v74, v74, v85
	v_sub_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, 0x3fc00000, v30
	v_add_f32_e32 v78, v78, v102
	v_sub_f32_e32 v74, v74, v84
	v_mul_f32_e32 v84, 0x3fc00000, v24
	v_sub_f32_e32 v78, v78, v84
	v_mul_f32_e32 v84, -0.5, v37
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v85, -0.5, v31
	v_add_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, 0.5, v39
	v_add_f32_e32 v82, v82, v85
	v_mul_f32_e32 v102, -0.5, v26
	v_add_f32_e32 v74, v74, v85
	v_sub_f32_e32 v79, v79, v84
	v_mul_f32_e32 v85, 0.5, v33
	v_add_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, -0.5, v41
	v_add_f32_e32 v83, v83, v102
	v_add_f32_e32 v78, v78, v102
	v_sub_f32_e32 v82, v82, v85
	v_mul_f32_e32 v102, 0.5, v12
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v84, -0.5, v35
	v_sub_f32_e32 v83, v83, v102
	v_add_f32_e32 v82, v82, v84
	v_mul_f32_e32 v84, -0.5, v8
	v_add_f32_e32 v83, v83, v84
	v_mul_f32_e32 v84, 0x3fc00000, v41
	v_add_f32_e32 v74, v74, v85
	v_add_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, 0x3fc00000, v35
	v_add_f32_e32 v78, v78, v102
	v_add_f32_e32 v74, v74, v84
	v_mul_f32_e32 v84, 0x3fc00000, v8
	v_add_f32_e32 v78, v78, v84
	v_mul_f32_e32 v84, 0.5, v42
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v84, 0.5, v14
	v_add_f32_e32 v82, v82, v84
	v_mul_f32_e32 v84, 0.5, v4
	v_add_f32_e32 v83, v83, v84
	v_mul_f32_e32 v84, 0x3fc00000, v42
	v_sub_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, 0x3fc00000, v14
	v_sub_f32_e32 v74, v74, v84
	v_mul_f32_e32 v84, 0x3fc00000, v4
	v_sub_f32_e32 v78, v78, v84
	v_mul_f32_e32 v84, 0.5, v43
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v85, 0.5, v38
	v_sub_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, 0.5, v44
	v_add_f32_e32 v82, v82, v85
	v_mul_f32_e32 v102, 0.5, v6
	v_sub_f32_e32 v74, v74, v85
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v85, 0.5, v40
	v_add_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, 0.5, v45
	v_add_f32_e32 v83, v83, v102
	v_sub_f32_e32 v78, v78, v102
	v_add_f32_e32 v82, v82, v85
	v_mul_f32_e32 v102, 0.5, v10
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v84, 0.5, v13
	v_add_f32_e32 v83, v83, v102
	v_add_f32_e32 v82, v82, v84
	v_mul_f32_e32 v84, 0.5, v9
	v_add_f32_e32 v83, v83, v84
	v_mul_f32_e32 v84, 0x3fc00000, v45
	v_add_f32_e32 v74, v74, v85
	v_add_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, 0x3fc00000, v13
	v_add_f32_e32 v78, v78, v102
	v_add_f32_e32 v74, v74, v84
	v_mul_f32_e32 v84, 0x3fc00000, v9
	v_add_f32_e32 v78, v78, v84
	v_mul_f32_e32 v84, 0x3fc00000, v47
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v85, 0x3fc00000, v7
	v_sub_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, 0x3fc00000, v48
	v_add_f32_e32 v82, v82, v85
	v_mul_f32_e32 v102, 0x3fc00000, v1
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v84, 0x3fc00000, v5
	v_add_f32_e32 v83, v83, v102
	v_add_f32_e32 v82, v82, v84
	v_mul_f32_e32 v84, 0x3fc00000, v2
	v_add_f32_e32 v83, v83, v84
	v_mul_f32_e32 v84, -0.5, v48
	v_sub_f32_e32 v74, v74, v85
	v_add_f32_e32 v73, v73, v84
	v_mul_f32_e32 v84, -0.5, v5
	v_sub_f32_e32 v78, v78, v102
	v_add_f32_e32 v74, v74, v84
	v_mul_f32_e32 v84, -0.5, v2
	v_add_f32_e32 v78, v78, v84
	v_mul_f32_e32 v84, 0x3fc00000, v49
	v_add_f32_e32 v79, v79, v84
	v_mul_f32_e32 v84, 0x3fc00000, v11
	v_add_f32_e32 v82, v82, v84
	v_mul_f32_e32 v84, 0x3fc00000, v3
	v_add_f32_e32 v85, v83, v84
	v_mul_f32_e32 v83, 0.5, v49
	v_add_f32_e32 v73, v73, v83
	v_mul_f32_e32 v83, 0.5, v11
	v_add_f32_e32 v74, v74, v83
	v_mul_f32_e32 v83, 0.5, v3
	v_mul_f32_e32 v102, 0x3fc00000, v50
	v_add_f32_e32 v78, v78, v83
	v_add_f32_e32 v83, v79, v102
	v_mul_f32_e32 v79, 0x3fc00000, v15
	v_add_f32_e32 v84, v82, v79
	v_add_f32_e32 v82, v73, v102
	v_add_f32_e32 v79, v74, v79
	v_mul_f32_e32 v73, v99, v99
	v_mul_f32_e32 v74, v100, v100
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, v97, v97
	v_add_f32_e32 v73, v74, v73
	v_mul_f32_e32 v74, 0x40400000, v98
	v_mul_f32_e32 v74, v98, v74
	v_sub_f32_e32 v73, v73, v74
	v_sub_f32_e32 v74, v42, v70
	v_sub_f32_e32 v97, v14, v71
	v_add_f32_e32 v73, v73, v69
	v_sub_f32_e32 v98, v4, v72
	v_add_f32_e32 v69, v97, v74
	v_add_f32_e32 v69, v98, v69
	v_mul_f32_e32 v99, 0x3eaaaaab, v69
	v_cmp_gt_f32_e64 s[20:21], 0, v99
	v_cndmask_b32_e64 v69, v99, -v99, s[20:21]
	v_add_f32_e32 v100, -2.0, v69
	v_cmp_gt_f32_e64 s[22:23], 0, v100
	v_add_f32_e32 v102, 0xc1000000, v69
	v_cndmask_b32_e64 v100, v100, -v100, s[22:23]
	v_cmp_gt_f32_e64 s[22:23], 0, v102
	v_cndmask_b32_e64 v102, v102, -v102, s[22:23]
	v_min_legacy_f32_e32 v100, v100, v102
	v_mul_f32_e32 v100, v100, v100
	v_add_f32_e32 v100, v101, v100
	v_add_f32_e32 v101, 0xc0a00000, v69
	v_cmp_gt_f32_e64 s[22:23], 0, v101
	v_add_f32_e32 v102, 0xc1880000, v69
	v_cndmask_b32_e64 v101, v101, -v101, s[22:23]
	v_cmp_gt_f32_e64 s[22:23], 0, v102
	v_cndmask_b32_e64 v102, v102, -v102, s[22:23]
	v_min_legacy_f32_e32 v101, v101, v102
	v_mul_f32_e32 v101, v101, v101
	v_add_f32_e32 v96, v96, v101
	v_add_f32_e32 v101, 0xc1100000, v69
	v_cmp_gt_f32_e64 s[22:23], 0, v101
	v_add_f32_e32 v102, 0xc1e80000, v69
	v_cndmask_b32_e64 v101, v101, -v101, s[22:23]
	v_cmp_gt_f32_e64 s[22:23], 0, v102
	v_cndmask_b32_e64 v102, v102, -v102, s[22:23]
	v_min_legacy_f32_e32 v101, v101, v102
	v_mul_f32_e32 v101, v101, v101
	v_add_f32_e32 v95, v95, v101
	v_add_f32_e32 v101, 0xc1500000, v69
	v_cmp_gt_f32_e64 s[22:23], 0, v101
	v_add_f32_e32 v102, 0xc2280000, v69
	v_cndmask_b32_e64 v101, v101, -v101, s[22:23]
	v_cmp_gt_f32_e64 s[22:23], 0, v102
	v_cndmask_b32_e64 v102, v102, -v102, s[22:23]
	v_min_legacy_f32_e32 v101, v101, v102
	v_mul_f32_e32 v101, v101, v101
	v_add_f32_e32 v94, v94, v101
	v_add_f32_e32 v101, 0xc1900000, v69
	v_cmp_gt_f32_e64 s[22:23], 0, v101
	v_add_f32_e32 v102, 0xc2700000, v69
	v_cndmask_b32_e64 v101, v101, -v101, s[22:23]
	v_cmp_gt_f32_e64 s[22:23], 0, v102
	v_cndmask_b32_e64 v102, v102, -v102, s[22:23]
	v_min_legacy_f32_e32 v101, v101, v102
	v_mul_f32_e32 v101, v101, v101
	v_add_f32_e32 v93, v93, v101
	v_add_f32_e32 v101, 0xc1c00000, v69
	v_cmp_gt_f32_e64 s[22:23], 0, v101
	v_add_f32_e32 v102, 0xc2a00000, v69
	v_cndmask_b32_e64 v101, v101, -v101, s[22:23]
	v_cmp_gt_f32_e64 s[22:23], 0, v102
	v_cndmask_b32_e64 v102, v102, -v102, s[22:23]
	v_min_legacy_f32_e32 v101, v101, v102
	v_mul_f32_e32 v101, v101, v101
	v_add_f32_e32 v92, v92, v101
	v_add_f32_e32 v101, 0xc2040000, v69
	v_cmp_gt_f32_e64 s[22:23], 0, v101
	v_add_f32_e32 v102, 0xc2d40000, v69
	v_cndmask_b32_e64 v101, v101, -v101, s[22:23]
	v_cmp_gt_f32_e64 s[22:23], 0, v102
	v_cndmask_b32_e64 v102, v102, -v102, s[22:23]
	v_min_legacy_f32_e32 v101, v101, v102
	v_mul_f32_e32 v101, v101, v101
	v_mul_f32_e32 v74, v74, v74
	v_mul_f32_e32 v97, v97, v97
	v_add_f32_e32 v91, v91, v101
	v_add_f32_e32 v101, 0xc23c0000, v69
	v_add_f32_e32 v74, v97, v74
	v_mul_f32_e32 v97, v98, v98
	v_cmp_gt_f32_e64 s[22:23], 0, v101
	v_add_f32_e32 v102, 0xc3370000, v69
	v_add_f32_e32 v74, v97, v74
	v_mul_f32_e32 v97, 0x40400000, v99
	v_cndmask_b32_e64 v101, v101, -v101, s[22:23]
	v_cmp_gt_f32_e64 s[22:23], 0, v102
	v_mul_f32_e32 v97, v99, v97
	v_cndmask_b32_e64 v102, v102, -v102, s[22:23]
	v_sub_f32_e32 v74, v74, v97
	v_sub_f32_e32 v97, v43, v70
	v_sub_f32_e32 v98, v38, v71
	v_min_legacy_f32_e32 v101, v101, v102
	v_add_f32_e32 v74, v73, v74
	v_sub_f32_e32 v99, v6, v72
	v_add_f32_e32 v73, v98, v97
	v_mul_f32_e32 v101, v101, v101
	v_add_f32_e32 v73, v99, v73
	v_add_f32_e32 v76, v76, v101
	v_mul_f32_e32 v101, 0x3eaaaaab, v73
	v_cmp_gt_f32_e64 s[22:23], 0, v101
	v_cndmask_b32_e64 v73, v101, -v101, s[22:23]
	v_mul_f32_e32 v103, 0x3fc00000, v0
	v_add_f32_e32 v102, -2.0, v73
	v_add_f32_e32 v85, v85, v103
	v_add_f32_e32 v78, v78, v103
	v_cmp_gt_f32_e64 s[24:25], 0, v102
	v_add_f32_e32 v103, 0xc1000000, v73
	v_cndmask_b32_e64 v102, v102, -v102, s[24:25]
	v_cmp_gt_f32_e64 s[24:25], 0, v103
	v_cndmask_b32_e64 v103, v103, -v103, s[24:25]
	v_min_legacy_f32_e32 v102, v102, v103
	v_add_f32_e32 v103, 0xc0a00000, v73
	v_cmp_gt_f32_e64 s[24:25], 0, v103
	v_add_f32_e32 v104, 0xc1880000, v73
	v_cndmask_b32_e64 v103, v103, -v103, s[24:25]
	v_cmp_gt_f32_e64 s[24:25], 0, v104
	v_cndmask_b32_e64 v104, v104, -v104, s[24:25]
	v_min_legacy_f32_e32 v103, v103, v104
	v_add_f32_e32 v104, 0xc1100000, v73
	v_cmp_gt_f32_e64 s[24:25], 0, v104
	v_add_f32_e32 v105, 0xc1e80000, v73
	v_cndmask_b32_e64 v104, v104, -v104, s[24:25]
	v_cmp_gt_f32_e64 s[24:25], 0, v105
	v_cndmask_b32_e64 v105, v105, -v105, s[24:25]
	v_min_legacy_f32_e32 v104, v104, v105
	v_add_f32_e32 v105, 0xc1500000, v73
	v_cmp_gt_f32_e64 s[24:25], 0, v105
	v_add_f32_e32 v106, 0xc2280000, v73
	v_cndmask_b32_e64 v105, v105, -v105, s[24:25]
	v_cmp_gt_f32_e64 s[24:25], 0, v106
	v_cndmask_b32_e64 v106, v106, -v106, s[24:25]
	v_min_legacy_f32_e32 v105, v105, v106
	v_add_f32_e32 v106, 0xc1900000, v73
	v_cmp_gt_f32_e64 s[24:25], 0, v106
	v_add_f32_e32 v107, 0xc2700000, v73
	v_cndmask_b32_e64 v106, v106, -v106, s[24:25]
	v_cmp_gt_f32_e64 s[24:25], 0, v107
	v_cndmask_b32_e64 v107, v107, -v107, s[24:25]
	v_min_legacy_f32_e32 v106, v106, v107
	v_add_f32_e32 v107, 0xc1c00000, v73
	v_cmp_gt_f32_e64 s[24:25], 0, v107
	v_add_f32_e32 v108, 0xc2a00000, v73
	v_cndmask_b32_e64 v107, v107, -v107, s[24:25]
	v_cmp_gt_f32_e64 s[24:25], 0, v108
	v_cndmask_b32_e64 v108, v108, -v108, s[24:25]
	v_min_legacy_f32_e32 v107, v107, v108
	v_add_f32_e32 v108, 0xc2040000, v73
	v_cmp_gt_f32_e64 s[24:25], 0, v108
	v_add_f32_e32 v109, 0xc2d40000, v73
	v_cndmask_b32_e64 v108, v108, -v108, s[24:25]
	v_cmp_gt_f32_e64 s[24:25], 0, v109
	v_cndmask_b32_e64 v109, v109, -v109, s[24:25]
	v_min_legacy_f32_e32 v108, v108, v109
	v_add_f32_e32 v109, 0xc23c0000, v73
	v_cmp_gt_f32_e64 s[24:25], 0, v109
	v_add_f32_e32 v110, 0xc3370000, v73
	v_cndmask_b32_e64 v109, v109, -v109, s[24:25]
	v_cmp_gt_f32_e64 s[24:25], 0, v110
	v_cndmask_b32_e64 v110, v110, -v110, s[24:25]
	v_min_legacy_f32_e32 v109, v109, v110
	v_mul_f32_e32 v109, v109, v109
	v_add_f32_e32 v109, v109, v76
	v_mul_f32_e32 v76, v97, v97
	v_mul_f32_e32 v97, v98, v98
	v_add_f32_e32 v76, v97, v76
	v_mul_f32_e32 v97, v99, v99
	v_add_f32_e32 v76, v97, v76
	v_mul_f32_e32 v97, 0x40400000, v101
	v_mul_f32_e32 v97, v101, v97
	v_sub_f32_e32 v76, v76, v97
	v_sub_f32_e32 v97, v44, v66
	v_sub_f32_e32 v98, v40, v67
	v_add_f32_e32 v76, v76, v74
	v_sub_f32_e32 v99, v10, v68
	v_add_f32_e32 v74, v98, v97
	v_add_f32_e32 v74, v99, v74
	v_mul_f32_e32 v101, 0x3eaaaaab, v74
	v_cmp_gt_f32_e64 s[24:25], 0, v101
	v_cndmask_b32_e64 v74, v101, -v101, s[24:25]
	v_add_f32_e32 v110, -2.0, v74
	v_cmp_gt_f32_e64 s[26:27], 0, v110
	v_add_f32_e32 v111, 0xc1000000, v74
	v_cndmask_b32_e64 v110, v110, -v110, s[26:27]
	v_cmp_gt_f32_e64 s[26:27], 0, v111
	v_mul_f32_e32 v102, v102, v102
	v_cndmask_b32_e64 v111, v111, -v111, s[26:27]
	v_add_f32_e32 v100, v102, v100
	v_min_legacy_f32_e32 v110, v110, v111
	v_cndmask_b32_e64 v102, v100, v90, s[14:15]
	v_mul_f32_e32 v110, v110, v110
	v_add_f32_e32 v102, v110, v102
	v_add_f32_e32 v110, 0xc0a00000, v74
	v_cmp_gt_f32_e64 s[26:27], 0, v110
	v_add_f32_e32 v111, 0xc1880000, v74
	v_cndmask_b32_e64 v110, v110, -v110, s[26:27]
	v_cmp_gt_f32_e64 s[26:27], 0, v111
	v_mul_f32_e32 v103, v103, v103
	v_cndmask_b32_e64 v111, v111, -v111, s[26:27]
	v_add_f32_e32 v96, v103, v96
	v_min_legacy_f32_e32 v110, v110, v111
	v_cndmask_b32_e64 v103, v96, v89, s[14:15]
	v_mul_f32_e32 v110, v110, v110
	v_add_f32_e32 v103, v110, v103
	v_add_f32_e32 v110, 0xc1100000, v74
	v_cmp_gt_f32_e64 s[26:27], 0, v110
	v_add_f32_e32 v111, 0xc1e80000, v74
	v_cndmask_b32_e64 v110, v110, -v110, s[26:27]
	v_cmp_gt_f32_e64 s[26:27], 0, v111
	v_mul_f32_e32 v104, v104, v104
	v_cndmask_b32_e64 v111, v111, -v111, s[26:27]
	v_add_f32_e32 v95, v104, v95
	v_min_legacy_f32_e32 v110, v110, v111
	v_cndmask_b32_e64 v104, v95, v88, s[14:15]
	v_mul_f32_e32 v110, v110, v110
	v_add_f32_e32 v104, v110, v104
	v_add_f32_e32 v110, 0xc1500000, v74
	v_cmp_gt_f32_e64 s[26:27], 0, v110
	v_add_f32_e32 v111, 0xc2280000, v74
	v_cndmask_b32_e64 v110, v110, -v110, s[26:27]
	v_cmp_gt_f32_e64 s[26:27], 0, v111
	v_mul_f32_e32 v105, v105, v105
	v_cndmask_b32_e64 v111, v111, -v111, s[26:27]
	v_add_f32_e32 v94, v105, v94
	v_min_legacy_f32_e32 v110, v110, v111
	v_cndmask_b32_e64 v105, v94, v87, s[14:15]
	v_mul_f32_e32 v110, v110, v110
	v_add_f32_e32 v105, v110, v105
	v_add_f32_e32 v110, 0xc1900000, v74
	v_cmp_gt_f32_e64 s[26:27], 0, v110
	v_add_f32_e32 v111, 0xc2700000, v74
	v_cndmask_b32_e64 v110, v110, -v110, s[26:27]
	v_cmp_gt_f32_e64 s[26:27], 0, v111
	v_mul_f32_e32 v106, v106, v106
	v_cndmask_b32_e64 v111, v111, -v111, s[26:27]
	v_add_f32_e32 v93, v106, v93
	v_min_legacy_f32_e32 v110, v110, v111
	v_cndmask_b32_e64 v106, v93, v86, s[14:15]
	v_mul_f32_e32 v110, v110, v110
	v_add_f32_e32 v106, v110, v106
	v_add_f32_e32 v110, 0xc1c00000, v74
	v_cmp_gt_f32_e64 s[26:27], 0, v110
	v_add_f32_e32 v111, 0xc2a00000, v74
	v_cndmask_b32_e64 v110, v110, -v110, s[26:27]
	v_cmp_gt_f32_e64 s[26:27], 0, v111
	v_mul_f32_e32 v107, v107, v107
	v_cndmask_b32_e64 v111, v111, -v111, s[26:27]
	v_add_f32_e32 v92, v107, v92
	v_min_legacy_f32_e32 v110, v110, v111
	v_cndmask_b32_e64 v107, v92, v81, s[14:15]
	v_mul_f32_e32 v110, v110, v110
	v_add_f32_e32 v107, v110, v107
	v_add_f32_e32 v110, 0xc2040000, v74
	v_cmp_gt_f32_e64 s[26:27], 0, v110
	v_add_f32_e32 v111, 0xc2d40000, v74
	v_cndmask_b32_e64 v110, v110, -v110, s[26:27]
	v_cmp_gt_f32_e64 s[26:27], 0, v111
	v_mul_f32_e32 v108, v108, v108
	v_cndmask_b32_e64 v111, v111, -v111, s[26:27]
	v_add_f32_e32 v91, v108, v91
	v_min_legacy_f32_e32 v110, v110, v111
	v_cndmask_b32_e64 v108, v91, v80, s[14:15]
	v_mul_f32_e32 v110, v110, v110
	v_add_f32_e32 v108, v110, v108
	v_add_f32_e32 v110, 0xc23c0000, v74
	v_cmp_gt_f32_e64 s[26:27], 0, v110
	v_add_f32_e32 v111, 0xc3370000, v74
	v_cndmask_b32_e64 v110, v110, -v110, s[26:27]
	v_cmp_gt_f32_e64 s[26:27], 0, v111
	v_cndmask_b32_e64 v111, v111, -v111, s[26:27]
	v_min_legacy_f32_e32 v110, v110, v111
	v_cndmask_b32_e64 v75, v109, v75, s[14:15]
	v_mul_f32_e32 v110, v110, v110
	v_add_f32_e32 v110, v110, v75
	v_mul_f32_e32 v75, v97, v97
	v_mul_f32_e32 v97, v98, v98
	v_add_f32_e32 v75, v97, v75
	v_mul_f32_e32 v97, v99, v99
	v_add_f32_e32 v75, v97, v75
	v_mul_f32_e32 v97, 0x40400000, v101
	v_mul_f32_e32 v97, v101, v97
	v_sub_f32_e32 v75, v75, v97
	v_sub_f32_e32 v97, v45, v66
	v_sub_f32_e32 v98, v13, v67
	v_add_f32_e32 v76, v75, v76
	v_sub_f32_e32 v99, v9, v68
	v_add_f32_e32 v75, v98, v97
	v_add_f32_e32 v75, v99, v75
	v_mul_f32_e32 v101, 0x3eaaaaab, v75
	v_cmp_gt_f32_e64 s[26:27], 0, v101
	v_cndmask_b32_e64 v75, v101, -v101, s[26:27]
	v_add_f32_e32 v111, -2.0, v75
	v_cmp_gt_f32_e64 s[28:29], 0, v111
	v_add_f32_e32 v112, 0xc1000000, v75
	v_cndmask_b32_e64 v111, v111, -v111, s[28:29]
	v_cmp_gt_f32_e64 s[28:29], 0, v112
	v_cndmask_b32_e64 v112, v112, -v112, s[28:29]
	v_min_legacy_f32_e32 v111, v111, v112
	v_mul_f32_e32 v111, v111, v111
	v_add_f32_e32 v102, v111, v102
	v_add_f32_e32 v111, 0xc0a00000, v75
	v_cmp_gt_f32_e64 s[28:29], 0, v111
	v_add_f32_e32 v112, 0xc1880000, v75
	v_cndmask_b32_e64 v111, v111, -v111, s[28:29]
	v_cmp_gt_f32_e64 s[28:29], 0, v112
	v_cndmask_b32_e64 v112, v112, -v112, s[28:29]
	v_min_legacy_f32_e32 v111, v111, v112
	v_mul_f32_e32 v111, v111, v111
	v_add_f32_e32 v103, v111, v103
	v_add_f32_e32 v111, 0xc1100000, v75
	v_cmp_gt_f32_e64 s[28:29], 0, v111
	v_add_f32_e32 v112, 0xc1e80000, v75
	v_cndmask_b32_e64 v111, v111, -v111, s[28:29]
	v_cmp_gt_f32_e64 s[28:29], 0, v112
	v_cndmask_b32_e64 v112, v112, -v112, s[28:29]
	v_min_legacy_f32_e32 v111, v111, v112
	v_mul_f32_e32 v111, v111, v111
	v_add_f32_e32 v104, v111, v104
	v_add_f32_e32 v111, 0xc1500000, v75
	v_cmp_gt_f32_e64 s[28:29], 0, v111
	v_add_f32_e32 v112, 0xc2280000, v75
	v_cndmask_b32_e64 v111, v111, -v111, s[28:29]
	v_cmp_gt_f32_e64 s[28:29], 0, v112
	v_cndmask_b32_e64 v112, v112, -v112, s[28:29]
	v_min_legacy_f32_e32 v111, v111, v112
	v_mul_f32_e32 v111, v111, v111
	v_add_f32_e32 v105, v111, v105
	v_add_f32_e32 v111, 0xc1900000, v75
	v_cmp_gt_f32_e64 s[28:29], 0, v111
	v_add_f32_e32 v112, 0xc2700000, v75
	v_cndmask_b32_e64 v111, v111, -v111, s[28:29]
	v_cmp_gt_f32_e64 s[28:29], 0, v112
	v_cndmask_b32_e64 v112, v112, -v112, s[28:29]
	v_min_legacy_f32_e32 v111, v111, v112
	v_mul_f32_e32 v111, v111, v111
	v_add_f32_e32 v106, v111, v106
	v_add_f32_e32 v111, 0xc1c00000, v75
	v_cmp_gt_f32_e64 s[28:29], 0, v111
	v_add_f32_e32 v112, 0xc2a00000, v75
	v_cndmask_b32_e64 v111, v111, -v111, s[28:29]
	v_cmp_gt_f32_e64 s[28:29], 0, v112
	v_cndmask_b32_e64 v112, v112, -v112, s[28:29]
	v_min_legacy_f32_e32 v111, v111, v112
	v_mul_f32_e32 v111, v111, v111
	v_add_f32_e32 v107, v111, v107
	v_add_f32_e32 v111, 0xc2040000, v75
	v_cmp_gt_f32_e64 s[28:29], 0, v111
	v_add_f32_e32 v112, 0xc2d40000, v75
	v_cndmask_b32_e64 v111, v111, -v111, s[28:29]
	v_cmp_gt_f32_e64 s[28:29], 0, v112
	v_cndmask_b32_e64 v112, v112, -v112, s[28:29]
	v_min_legacy_f32_e32 v111, v111, v112
	v_mul_f32_e32 v111, v111, v111
	v_mul_f32_e32 v97, v97, v97
	v_mul_f32_e32 v98, v98, v98
	v_add_f32_e32 v108, v111, v108
	v_add_f32_e32 v111, 0xc23c0000, v75
	v_add_f32_e32 v97, v98, v97
	v_mul_f32_e32 v98, v99, v99
	v_cmp_gt_f32_e64 s[28:29], 0, v111
	v_add_f32_e32 v112, 0xc3370000, v75
	v_add_f32_e32 v97, v98, v97
	v_mul_f32_e32 v98, 0x40400000, v101
	v_cndmask_b32_e64 v111, v111, -v111, s[28:29]
	v_cmp_gt_f32_e64 s[28:29], 0, v112
	v_mul_f32_e32 v98, v101, v98
	v_cndmask_b32_e64 v112, v112, -v112, s[28:29]
	v_sub_f32_e32 v97, v97, v98
	v_sub_f32_e32 v98, v47, v70
	v_sub_f32_e32 v99, v7, v71
	v_min_legacy_f32_e32 v111, v111, v112
	v_add_f32_e32 v97, v97, v76
	v_sub_f32_e32 v101, v1, v72
	v_add_f32_e32 v76, v99, v98
	v_mul_f32_e32 v111, v111, v111
	v_add_f32_e32 v76, v101, v76
	v_add_f32_e32 v110, v111, v110
	v_mul_f32_e32 v111, 0x3eaaaaab, v76
	v_cmp_gt_f32_e64 s[28:29], 0, v111
	v_cndmask_b32_e64 v76, v111, -v111, s[28:29]
	v_add_f32_e32 v112, -2.0, v76
	v_cmp_gt_f32_e64 s[30:31], 0, v112
	v_add_f32_e32 v113, 0xc1000000, v76
	v_cndmask_b32_e64 v112, v112, -v112, s[30:31]
	v_cmp_gt_f32_e64 s[30:31], 0, v113
	v_cndmask_b32_e64 v113, v113, -v113, s[30:31]
	v_min_legacy_f32_e32 v112, v112, v113
	v_mul_f32_e32 v112, v112, v112
	v_cndmask_b32_e64 v100, v102, v100, s[14:15]
	v_add_f32_e32 v100, v112, v100
	v_add_f32_e32 v112, 0xc0a00000, v76
	v_cmp_gt_f32_e64 s[30:31], 0, v112
	v_add_f32_e32 v113, 0xc1880000, v76
	v_cndmask_b32_e64 v112, v112, -v112, s[30:31]
	v_cmp_gt_f32_e64 s[30:31], 0, v113
	v_cndmask_b32_e64 v113, v113, -v113, s[30:31]
	v_min_legacy_f32_e32 v112, v112, v113
	v_cndmask_b32_e64 v96, v103, v96, s[14:15]
	v_mul_f32_e32 v112, v112, v112
	v_add_f32_e32 v96, v112, v96
	v_add_f32_e32 v112, 0xc1100000, v76
	v_cmp_gt_f32_e64 s[30:31], 0, v112
	v_add_f32_e32 v113, 0xc1e80000, v76
	v_cndmask_b32_e64 v112, v112, -v112, s[30:31]
	v_cmp_gt_f32_e64 s[30:31], 0, v113
	v_cndmask_b32_e64 v113, v113, -v113, s[30:31]
	v_min_legacy_f32_e32 v112, v112, v113
	v_cndmask_b32_e64 v95, v104, v95, s[14:15]
	v_mul_f32_e32 v112, v112, v112
	v_add_f32_e32 v95, v112, v95
	v_add_f32_e32 v112, 0xc1500000, v76
	v_cmp_gt_f32_e64 s[30:31], 0, v112
	v_add_f32_e32 v113, 0xc2280000, v76
	v_cndmask_b32_e64 v112, v112, -v112, s[30:31]
	v_cmp_gt_f32_e64 s[30:31], 0, v113
	v_cndmask_b32_e64 v113, v113, -v113, s[30:31]
	v_min_legacy_f32_e32 v112, v112, v113
	v_cndmask_b32_e64 v94, v105, v94, s[14:15]
	v_mul_f32_e32 v112, v112, v112
	v_add_f32_e32 v94, v112, v94
	v_add_f32_e32 v112, 0xc1900000, v76
	v_cmp_gt_f32_e64 s[30:31], 0, v112
	v_add_f32_e32 v113, 0xc2700000, v76
	v_cndmask_b32_e64 v112, v112, -v112, s[30:31]
	v_cmp_gt_f32_e64 s[30:31], 0, v113
	v_cndmask_b32_e64 v113, v113, -v113, s[30:31]
	v_min_legacy_f32_e32 v112, v112, v113
	v_cndmask_b32_e64 v93, v106, v93, s[14:15]
	v_mul_f32_e32 v112, v112, v112
	v_add_f32_e32 v93, v112, v93
	v_add_f32_e32 v112, 0xc1c00000, v76
	v_cmp_gt_f32_e64 s[30:31], 0, v112
	v_add_f32_e32 v113, 0xc2a00000, v76
	v_cndmask_b32_e64 v112, v112, -v112, s[30:31]
	v_cmp_gt_f32_e64 s[30:31], 0, v113
	v_cndmask_b32_e64 v113, v113, -v113, s[30:31]
	v_min_legacy_f32_e32 v112, v112, v113
	v_cndmask_b32_e64 v92, v107, v92, s[14:15]
	v_mul_f32_e32 v112, v112, v112
	v_add_f32_e32 v92, v112, v92
	v_add_f32_e32 v112, 0xc2040000, v76
	v_mul_f32_e32 v98, v98, v98
	v_mul_f32_e32 v99, v99, v99
	v_cmp_gt_f32_e64 s[30:31], 0, v112
	v_add_f32_e32 v113, 0xc2d40000, v76
	v_add_f32_e32 v98, v99, v98
	v_mul_f32_e32 v99, v101, v101
	v_cndmask_b32_e64 v112, v112, -v112, s[30:31]
	v_cmp_gt_f32_e64 s[30:31], 0, v113
	v_add_f32_e32 v98, v99, v98
	v_mul_f32_e32 v99, 0x40400000, v111
	v_cndmask_b32_e64 v113, v113, -v113, s[30:31]
	v_mul_f32_e32 v99, v111, v99
	v_min_legacy_f32_e32 v112, v112, v113
	v_sub_f32_e32 v98, v98, v99
	v_cndmask_b32_e64 v91, v108, v91, s[14:15]
	v_mul_f32_e32 v112, v112, v112
	v_add_f32_e32 v97, v98, v97
	v_sub_f32_e32 v98, v48, v70
	v_sub_f32_e32 v71, v5, v71
	v_add_f32_e32 v91, v112, v91
	v_add_f32_e32 v112, 0xc23c0000, v76
	v_sub_f32_e32 v72, v2, v72
	v_add_f32_e32 v70, v71, v98
	v_cmp_gt_f32_e64 s[30:31], 0, v112
	v_add_f32_e32 v113, 0xc3370000, v76
	v_add_f32_e32 v70, v72, v70
	v_cndmask_b32_e64 v112, v112, -v112, s[30:31]
	v_cmp_gt_f32_e64 s[30:31], 0, v113
	v_mul_f32_e32 v99, 0x3eaaaaab, v70
	v_cndmask_b32_e64 v113, v113, -v113, s[30:31]
	v_cmp_gt_f32_e64 s[30:31], 0, v99
	v_cndmask_b32_e64 v70, v99, -v99, s[30:31]
	v_add_f32_e32 v101, -2.0, v70
	v_cmp_gt_f32_e64 s[34:35], 0, v101
	v_add_f32_e32 v111, 0xc1000000, v70
	v_cndmask_b32_e64 v101, v101, -v101, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v111
	v_cndmask_b32_e64 v111, v111, -v111, s[34:35]
	v_min_legacy_f32_e32 v101, v101, v111
	v_mul_f32_e32 v101, v101, v101
	v_add_f32_e32 v100, v101, v100
	v_cndmask_b32_e64 v101, v100, v102, s[14:15]
	v_cndmask_b32_e64 v100, v90, v100, s[14:15]
	v_add_f32_e32 v90, 0xc0a00000, v70
	v_cmp_gt_f32_e64 s[34:35], 0, v90
	v_add_f32_e32 v102, 0xc1880000, v70
	v_cndmask_b32_e64 v90, v90, -v90, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v102
	v_cndmask_b32_e64 v102, v102, -v102, s[34:35]
	v_min_legacy_f32_e32 v90, v90, v102
	v_mul_f32_e32 v90, v90, v90
	v_add_f32_e32 v90, v90, v96
	v_cndmask_b32_e64 v102, v89, v90, s[14:15]
	v_add_f32_e32 v89, 0xc1100000, v70
	v_cndmask_b32_e64 v96, v90, v103, s[14:15]
	v_cmp_gt_f32_e64 s[34:35], 0, v89
	v_add_f32_e32 v90, 0xc1e80000, v70
	v_cndmask_b32_e64 v89, v89, -v89, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v90
	v_cndmask_b32_e64 v90, v90, -v90, s[34:35]
	v_min_legacy_f32_e32 v89, v89, v90
	v_mul_f32_e32 v89, v89, v89
	v_add_f32_e32 v89, v89, v95
	v_cndmask_b32_e64 v95, v88, v89, s[14:15]
	v_add_f32_e32 v88, 0xc1500000, v70
	v_cndmask_b32_e64 v90, v89, v104, s[14:15]
	v_cmp_gt_f32_e64 s[34:35], 0, v88
	v_add_f32_e32 v89, 0xc2280000, v70
	v_cndmask_b32_e64 v88, v88, -v88, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v89
	v_cndmask_b32_e64 v89, v89, -v89, s[34:35]
	v_min_legacy_f32_e32 v88, v88, v89
	v_mul_f32_e32 v88, v88, v88
	v_add_f32_e32 v88, v88, v94
	v_cndmask_b32_e64 v94, v87, v88, s[14:15]
	v_add_f32_e32 v87, 0xc1900000, v70
	v_cndmask_b32_e64 v89, v88, v105, s[14:15]
	v_cmp_gt_f32_e64 s[34:35], 0, v87
	v_add_f32_e32 v88, 0xc2700000, v70
	v_cndmask_b32_e64 v87, v87, -v87, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v88
	v_cndmask_b32_e64 v88, v88, -v88, s[34:35]
	v_min_legacy_f32_e32 v87, v87, v88
	v_mul_f32_e32 v87, v87, v87
	v_add_f32_e32 v87, v87, v93
	v_cndmask_b32_e64 v93, v86, v87, s[14:15]
	v_add_f32_e32 v86, 0xc1c00000, v70
	v_cndmask_b32_e64 v88, v87, v106, s[14:15]
	v_cmp_gt_f32_e64 s[34:35], 0, v86
	v_add_f32_e32 v87, 0xc2a00000, v70
	v_cndmask_b32_e64 v86, v86, -v86, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v87
	v_cndmask_b32_e64 v87, v87, -v87, s[34:35]
	v_min_legacy_f32_e32 v86, v86, v87
	v_mul_f32_e32 v86, v86, v86
	v_add_f32_e32 v86, v86, v92
	v_cndmask_b32_e64 v92, v81, v86, s[14:15]
	v_add_f32_e32 v81, 0xc2040000, v70
	v_cndmask_b32_e64 v87, v86, v107, s[14:15]
	v_cmp_gt_f32_e64 s[34:35], 0, v81
	v_add_f32_e32 v86, 0xc2d40000, v70
	v_cndmask_b32_e64 v81, v81, -v81, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v86
	v_cndmask_b32_e64 v86, v86, -v86, s[34:35]
	v_min_legacy_f32_e32 v81, v81, v86
	v_mul_f32_e32 v81, v81, v81
	v_add_f32_e32 v81, v81, v91
	v_cndmask_b32_e64 v91, v80, v81, s[14:15]
	v_add_f32_e32 v80, 0xc23c0000, v70
	v_cndmask_b32_e64 v86, v81, v108, s[14:15]
	v_cmp_gt_f32_e64 s[34:35], 0, v80
	v_add_f32_e32 v81, 0xc3370000, v70
	v_cndmask_b32_e64 v80, v80, -v80, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v81
	v_min_legacy_f32_e32 v112, v112, v113
	v_cndmask_b32_e64 v81, v81, -v81, s[34:35]
	v_cndmask_b32_e64 v109, v110, v109, s[14:15]
	v_mul_f32_e32 v112, v112, v112
	v_min_legacy_f32_e32 v80, v80, v81
	v_add_f32_e32 v109, v112, v109
	v_mul_f32_e32 v80, v80, v80
	v_add_f32_e32 v80, v80, v109
	v_cndmask_b32_e64 v81, v80, v110, s[14:15]
	v_cndmask_b32_e64 v77, v77, v80, s[14:15]
	v_mul_f32_e32 v80, v98, v98
	v_mul_f32_e32 v71, v71, v71
	v_add_f32_e32 v71, v71, v80
	v_mul_f32_e32 v72, v72, v72
	v_add_f32_e32 v71, v72, v71
	v_mul_f32_e32 v72, 0x40400000, v99
	v_mul_f32_e32 v72, v99, v72
	v_sub_f32_e32 v71, v71, v72
	v_add_f32_e32 v72, v71, v97
	v_sub_f32_e32 v80, v49, v66
	v_sub_f32_e32 v97, v11, v67
	v_sub_f32_e32 v98, v3, v68
	v_add_f32_e32 v71, v97, v80
	v_add_f32_e32 v71, v98, v71
	v_mul_f32_e32 v99, 0x3eaaaaab, v71
	v_cndmask_b32_e64 v63, 0, 1, s[14:15]
	v_cmp_gt_f32_e64 s[14:15], 0, v99
	v_cndmask_b32_e64 v71, v99, -v99, s[14:15]
	v_add_f32_e32 v103, -2.0, v71
	v_cmp_gt_f32_e64 s[34:35], 0, v103
	v_add_f32_e32 v104, 0xc1000000, v71
	v_cndmask_b32_e64 v103, v103, -v103, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v104
	v_cndmask_b32_e64 v104, v104, -v104, s[34:35]
	v_min_legacy_f32_e32 v103, v103, v104
	v_mul_f32_e32 v103, v103, v103
	v_add_f32_e32 v101, v103, v101
	v_add_f32_e32 v103, 0xc0a00000, v71
	v_cmp_gt_f32_e64 s[34:35], 0, v103
	v_add_f32_e32 v104, 0xc1880000, v71
	v_cndmask_b32_e64 v103, v103, -v103, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v104
	v_cndmask_b32_e64 v104, v104, -v104, s[34:35]
	v_min_legacy_f32_e32 v103, v103, v104
	v_mul_f32_e32 v103, v103, v103
	v_add_f32_e32 v96, v103, v96
	v_add_f32_e32 v103, 0xc1100000, v71
	v_cmp_gt_f32_e64 s[34:35], 0, v103
	v_add_f32_e32 v104, 0xc1e80000, v71
	v_cndmask_b32_e64 v103, v103, -v103, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v104
	v_cndmask_b32_e64 v104, v104, -v104, s[34:35]
	v_min_legacy_f32_e32 v103, v103, v104
	v_mul_f32_e32 v103, v103, v103
	v_add_f32_e32 v90, v103, v90
	v_add_f32_e32 v103, 0xc1500000, v71
	v_cmp_gt_f32_e64 s[34:35], 0, v103
	v_add_f32_e32 v104, 0xc2280000, v71
	v_cndmask_b32_e64 v103, v103, -v103, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v104
	v_cndmask_b32_e64 v104, v104, -v104, s[34:35]
	v_min_legacy_f32_e32 v103, v103, v104
	v_mul_f32_e32 v103, v103, v103
	v_add_f32_e32 v89, v103, v89
	v_add_f32_e32 v103, 0xc1900000, v71
	v_cmp_gt_f32_e64 s[34:35], 0, v103
	v_add_f32_e32 v104, 0xc2700000, v71
	v_cndmask_b32_e64 v103, v103, -v103, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v104
	v_cndmask_b32_e64 v104, v104, -v104, s[34:35]
	v_min_legacy_f32_e32 v103, v103, v104
	v_mul_f32_e32 v103, v103, v103
	v_add_f32_e32 v88, v103, v88
	v_add_f32_e32 v103, 0xc1c00000, v71
	v_cmp_gt_f32_e64 s[34:35], 0, v103
	v_add_f32_e32 v104, 0xc2a00000, v71
	v_cndmask_b32_e64 v103, v103, -v103, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v104
	v_cndmask_b32_e64 v104, v104, -v104, s[34:35]
	v_min_legacy_f32_e32 v103, v103, v104
	v_mul_f32_e32 v103, v103, v103
	v_add_f32_e32 v103, v103, v87
	v_add_f32_e32 v87, 0xc2040000, v71
	v_cmp_gt_f32_e64 s[34:35], 0, v87
	v_add_f32_e32 v104, 0xc2d40000, v71
	v_cndmask_b32_e64 v87, v87, -v87, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v104
	v_cndmask_b32_e64 v104, v104, -v104, s[34:35]
	v_min_legacy_f32_e32 v87, v87, v104
	v_mul_f32_e32 v87, v87, v87
	v_add_f32_e32 v104, v87, v86
	v_add_f32_e32 v86, 0xc23c0000, v71
	v_cmp_gt_f32_e64 s[34:35], 0, v86
	v_add_f32_e32 v87, 0xc3370000, v71
	v_cndmask_b32_e64 v86, v86, -v86, s[34:35]
	v_cmp_gt_f32_e64 s[34:35], 0, v87
	v_cndmask_b32_e64 v87, v87, -v87, s[34:35]
	v_min_legacy_f32_e32 v86, v86, v87
	v_mul_f32_e32 v86, v86, v86
	v_add_f32_e32 v105, v86, v81
	v_mul_f32_e32 v80, v80, v80
	v_mul_f32_e32 v81, v97, v97
	v_add_f32_e32 v80, v81, v80
	v_mul_f32_e32 v81, v98, v98
	v_sub_f32_e32 v97, v50, v66
	v_sub_f32_e32 v98, v15, v67
	v_sub_f32_e32 v68, v0, v68
	v_add_f32_e32 v66, v98, v97
	v_add_f32_e32 v80, v81, v80
	v_mul_f32_e32 v81, 0x40400000, v99
	v_add_f32_e32 v66, v68, v66
	v_mul_f32_e32 v81, v99, v81
	v_mul_f32_e32 v99, 0x3eaaaaab, v66
	v_cmp_gt_f32_e64 s[34:35], 0, v99
	v_cndmask_b32_e64 v66, v99, -v99, s[34:35]
	v_sub_f32_e32 v80, v80, v81
	v_add_f32_e32 v67, -2.0, v66
	v_add_f32_e32 v72, v80, v72
	v_cmp_gt_f32_e64 s[36:37], 0, v67
	v_add_f32_e32 v80, 0xc1000000, v66
	v_cndmask_b32_e64 v67, v67, -v67, s[36:37]
	v_cmp_gt_f32_e64 s[36:37], 0, v80
	v_cndmask_b32_e64 v80, v80, -v80, s[36:37]
	v_min_legacy_f32_e32 v67, v67, v80
	v_mul_f32_e32 v67, v67, v67
	v_add_f32_e32 v80, v67, v101
	v_add_f32_e32 v67, 0xc0a00000, v66
	v_cmp_gt_f32_e64 s[36:37], 0, v67
	v_add_f32_e32 v81, 0xc1880000, v66
	v_cndmask_b32_e64 v67, v67, -v67, s[36:37]
	v_cmp_gt_f32_e64 s[36:37], 0, v81
	v_cndmask_b32_e64 v81, v81, -v81, s[36:37]
	v_min_legacy_f32_e32 v67, v67, v81
	v_mul_f32_e32 v67, v67, v67
	v_add_f32_e32 v81, v67, v96
	v_add_f32_e32 v67, 0xc1100000, v66
	v_cmp_gt_f32_e64 s[36:37], 0, v67
	v_add_f32_e32 v86, 0xc1e80000, v66
	v_cndmask_b32_e64 v67, v67, -v67, s[36:37]
	v_cmp_gt_f32_e64 s[36:37], 0, v86
	v_cndmask_b32_e64 v86, v86, -v86, s[36:37]
	v_min_legacy_f32_e32 v67, v67, v86
	v_mul_f32_e32 v67, v67, v67
	v_add_f32_e32 v86, v67, v90
	v_add_f32_e32 v67, 0xc1500000, v66
	v_cmp_gt_f32_e64 s[36:37], 0, v67
	v_add_f32_e32 v87, 0xc2280000, v66
	v_cndmask_b32_e64 v67, v67, -v67, s[36:37]
	v_cmp_gt_f32_e64 s[36:37], 0, v87
	v_cndmask_b32_e64 v87, v87, -v87, s[36:37]
	v_min_legacy_f32_e32 v67, v67, v87
	v_mul_f32_e32 v67, v67, v67
	v_add_f32_e32 v87, v67, v89
	v_add_f32_e32 v67, 0xc1900000, v66
	v_cmp_gt_f32_e64 s[36:37], 0, v67
	v_add_f32_e32 v89, 0xc2700000, v66
	v_cndmask_b32_e64 v67, v67, -v67, s[36:37]
	v_cmp_gt_f32_e64 s[36:37], 0, v89
	v_cndmask_b32_e64 v89, v89, -v89, s[36:37]
	v_min_legacy_f32_e32 v67, v67, v89
	v_mul_f32_e32 v67, v67, v67
	v_add_f32_e32 v88, v67, v88
	v_add_f32_e32 v67, 0xc1c00000, v66
	v_cmp_gt_f32_e64 s[36:37], 0, v67
	v_add_f32_e32 v89, 0xc2a00000, v66
	v_cndmask_b32_e64 v67, v67, -v67, s[36:37]
	v_cmp_gt_f32_e64 s[36:37], 0, v89
	v_cndmask_b32_e64 v89, v89, -v89, s[36:37]
	v_min_legacy_f32_e32 v67, v67, v89
	v_mul_f32_e32 v67, v67, v67
	v_add_f32_e32 v89, v67, v103
	v_add_f32_e32 v67, 0xc2040000, v66
	v_cmp_gt_f32_e64 s[36:37], 0, v67
	v_add_f32_e32 v90, 0xc2d40000, v66
	v_cndmask_b32_e64 v67, v67, -v67, s[36:37]
	v_cmp_gt_f32_e64 s[36:37], 0, v90
	v_cndmask_b32_e64 v90, v90, -v90, s[36:37]
	v_min_legacy_f32_e32 v67, v67, v90
	v_mul_f32_e32 v67, v67, v67
	v_add_f32_e32 v90, v67, v104
	v_add_f32_e32 v67, 0xc23c0000, v66
	v_cmp_gt_f32_e64 s[36:37], 0, v67
	v_add_f32_e32 v96, 0xc3370000, v66
	v_cndmask_b32_e64 v67, v67, -v67, s[36:37]
	v_cmp_gt_f32_e64 s[36:37], 0, v96
	v_cndmask_b32_e64 v96, v96, -v96, s[36:37]
	v_min_legacy_f32_e32 v67, v67, v96
	v_mul_f32_e32 v96, v97, v97
	v_mul_f32_e32 v97, v98, v98
	v_add_f32_e32 v96, v97, v96
	v_mul_f32_e32 v68, v68, v68
	v_add_f32_e32 v68, v68, v96
	v_mul_f32_e32 v96, 0x40400000, v99
	v_mul_f32_e32 v96, v99, v96
	v_sub_f32_e32 v68, v68, v96
	v_add_f32_e32 v72, v68, v72
	v_min_f32_e32 v68, 0x4e6e6b28, v100
	v_cmp_lt_f32_e64 s[36:37], v102, v68
	v_cndmask_b32_e64 v68, v68, v102, s[36:37]
	v_cndmask_b32_e64 v96, 0, 1, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v95, v68
	v_cndmask_b32_e64 v68, v68, v95, s[36:37]
	v_cndmask_b32_e64 v96, v96, 2, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v94, v68
	v_cndmask_b32_e64 v68, v68, v94, s[36:37]
	v_cndmask_b32_e64 v95, v96, 3, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v93, v68
	v_cndmask_b32_e64 v68, v68, v93, s[36:37]
	v_cndmask_b32_e64 v94, v95, 4, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v92, v68
	v_add_f32_e32 v57, v57, v60
	v_add_f32_e32 v55, v55, v58
	v_add_f32_e32 v58, v82, v83
	v_cndmask_b32_e64 v68, v68, v92, s[36:37]
	v_mul_f32_e32 v57, 0.5, v57
	v_add_f32_e32 v56, v56, v59
	v_add_f32_e32 v59, v79, v84
	v_mul_f32_e32 v58, 0x3d99999a, v58
	v_cndmask_b32_e64 v93, v94, 5, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v91, v68
	v_mul_f32_e32 v56, 0.5, v56
	v_add_f32_e32 v60, v78, v85
	v_sub_f32_e32 v57, v57, v58
	v_mul_f32_e32 v58, 0x3d99999a, v59
	v_cndmask_b32_e64 v91, v68, v91, s[36:37]
	v_mul_f32_e32 v55, 0.5, v55
	v_sub_f32_e32 v56, v56, v58
	v_mul_f32_e32 v58, 0x3d99999a, v60
	v_cndmask_b32_e64 v92, v93, 6, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v77, v91
	v_sub_f32_e32 v55, v55, v58
	v_mul_f32_e32 v58, 0x3e4ccccd, v83
	v_cndmask_b32_e64 v77, v91, v77, s[36:37]
	v_add_f32_e32 v59, v58, v57
	v_mul_f32_e32 v58, 0x3e4ccccd, v84
	v_mul_f32_e32 v77, 0x40400000, v77
	v_add_f32_e32 v60, v58, v56
	v_mul_f32_e32 v58, 0x3e4ccccd, v85
	v_add_f32_e32 v72, v72, v77
	v_add_f32_e32 v77, v58, v55
	v_mul_f32_e32 v58, 0x3e4ccccd, v82
	v_add_f32_e32 v82, v58, v57
	v_mul_f32_e32 v58, 0x3e4ccccd, v79
	v_add_f32_e32 v79, v58, v56
	v_mul_f32_e32 v58, 0x3e4ccccd, v78
	v_add_f32_e32 v83, v58, v55
	v_min_legacy_f32_e32 v58, 0x437f0000, v57
	v_mul_f32_e32 v58, 0x3e7cfcfd, v58
	v_cndmask_b32_e64 v68, v92, 7, s[36:37]
	v_add_f32_e32 v58, 0.5, v58
	v_cmp_ngt_f32_e64 s[36:37], 0, v57
	v_cndmask_b32_e64 v57, 0.5, v58, s[36:37]
	v_min_legacy_f32_e32 v58, 0x437f0000, v56
	v_mul_f32_e32 v58, 0x3efefeff, v58
	v_add_f32_e32 v58, 0.5, v58
	v_cmp_ngt_f32_e64 s[36:37], 0, v56
	v_cndmask_b32_e64 v56, 0.5, v58, s[36:37]
	v_cvt_u32_f32_e32 v58, v56
	v_min_legacy_f32_e32 v56, 0x437f0000, v55
	v_mul_f32_e32 v56, 0x3e7cfcfd, v56
	v_add_f32_e32 v56, 0.5, v56
	v_cmp_ngt_f32_e64 s[36:37], 0, v55
	v_cndmask_b32_e64 v55, 0.5, v56, s[36:37]
	v_min_legacy_f32_e32 v56, 0x437f0000, v59
	v_mul_f32_e32 v56, 0x3e7cfcfd, v56
	v_cmp_ngt_f32_e64 s[36:37], 0, v59
	v_min_legacy_f32_e32 v59, 0x437f0000, v60
	v_add_f32_e32 v56, 0.5, v56
	v_mul_f32_e32 v59, 0x3efefeff, v59
	v_cndmask_b32_e64 v56, 0.5, v56, s[36:37]
	v_add_f32_e32 v59, 0.5, v59
	v_cmp_ngt_f32_e64 s[36:37], 0, v60
	v_min_legacy_f32_e32 v60, 0x437f0000, v77
	v_cndmask_b32_e64 v59, 0.5, v59, s[36:37]
	v_mul_f32_e32 v60, 0x3e7cfcfd, v60
	v_cmp_ngt_f32_e64 s[36:37], 0, v77
	v_min_legacy_f32_e32 v77, 0x437f0000, v82
	v_add_f32_e32 v60, 0.5, v60
	v_mul_f32_e32 v77, 0x3e7cfcfd, v77
	v_cndmask_b32_e64 v60, 0.5, v60, s[36:37]
	v_add_f32_e32 v77, 0.5, v77
	v_cmp_ngt_f32_e64 s[36:37], 0, v82
	v_cvt_u32_f32_e32 v56, v56
	v_cndmask_b32_e64 v77, 0.5, v77, s[36:37]
	v_cvt_u32_f32_e32 v57, v57
	v_cvt_u32_f32_e32 v77, v77
	v_min_legacy_f32_e32 v78, 0x437f0000, v79
	v_mul_f32_e32 v78, 0x3efefeff, v78
	v_add_f32_e32 v78, 0.5, v78
	v_cmp_ngt_f32_e64 s[36:37], 0, v79
	v_min_legacy_f32_e32 v79, 0x437f0000, v83
	v_lshlrev_b32_e32 v84, 2, v56
	v_lshrrev_b32_e32 v85, 4, v56
	v_cndmask_b32_e64 v78, 0.5, v78, s[36:37]
	v_mul_f32_e32 v79, 0x3e7cfcfd, v79
	v_cmp_ngt_f32_e64 s[36:37], 0, v83
	v_lshlrev_b32_e32 v82, 2, v57
	v_lshrrev_b32_e32 v83, 4, v57
	v_or_b32_e32 v84, v84, v85
	v_lshlrev_b32_e32 v85, 2, v77
	v_lshrrev_b32_e32 v91, 4, v77
	v_add_f32_e32 v79, 0.5, v79
	v_or_b32_e32 v83, v82, v83
	v_or_b32_e32 v85, v85, v91
	v_cndmask_b32_e64 v79, 0.5, v79, s[36:37]
	v_sub_i32_e64 v84, s[36:37], v84, v83
	v_cvt_f32_i32_e32 v91, v83
	v_sub_i32_e64 v85, s[36:37], v85, v83
	v_lshlrev_b32_e32 v83, 2, v83
	v_or_b32_e32 v83, 2, v83
	v_add_i32_e64 v92, s[36:37], v83, v85
	v_ashrrev_i32_e32 v93, 2, v92
	v_cvt_f32_i32_e32 v94, v93
	v_min_legacy_f32_e32 v91, 0x437f0000, v91
	v_cmp_lt_i32_e64 s[36:37], -1, v82
	v_cndmask_b32_e64 v82, 0, v91, s[36:37]
	v_sub_f32_e32 v28, v82, v28
	v_min_legacy_f32_e32 v82, 0x437f0000, v94
	v_cmp_lt_i32_e64 s[36:37], -1, v93
	v_lshlrev_b32_e32 v91, 1, v85
	v_cndmask_b32_e64 v82, 0, v82, s[36:37]
	v_add_i32_e64 v91, s[36:37], v91, v83
	v_ashrrev_i32_e32 v93, 2, v91
	v_cvt_f32_i32_e32 v94, v93
	v_sub_f32_e32 v29, v82, v29
	v_mul_lo_u32 v82, v85, 3
	v_mul_f32_e32 v28, v28, v28
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v28, v29
	v_min_legacy_f32_e32 v29, 0x437f0000, v94
	v_cmp_lt_i32_e64 s[36:37], -1, v93
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v82, s[36:37], v82, v83
	v_ashrrev_i32_e32 v85, 2, v82
	v_cvt_f32_i32_e32 v93, v85
	v_sub_f32_e32 v29, v29, v32
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v28, v29
	v_min_legacy_f32_e32 v29, 0x437f0000, v93
	v_cmp_lt_i32_e64 s[36:37], -1, v85
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v32, s[36:37], v83, v84
	v_ashrrev_i32_e32 v32, 2, v32
	v_cvt_f32_i32_e32 v85, v32
	v_sub_f32_e32 v29, v29, v34
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v85
	v_cmp_lt_i32_e64 s[36:37], -1, v32
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v32, s[36:37], v92, v84
	v_ashrrev_i32_e32 v32, 2, v32
	v_cvt_f32_i32_e32 v34, v32
	v_sub_f32_e32 v29, v29, v36
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v34
	v_cmp_lt_i32_e64 s[36:37], -1, v32
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v32, s[36:37], v91, v84
	v_ashrrev_i32_e32 v32, 2, v32
	v_cvt_f32_i32_e32 v34, v32
	v_sub_f32_e32 v29, v29, v37
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v34
	v_cmp_lt_i32_e64 s[36:37], -1, v32
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v32, s[36:37], v82, v84
	v_ashrrev_i32_e32 v32, 2, v32
	v_cvt_f32_i32_e32 v34, v32
	v_sub_f32_e32 v29, v29, v39
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v34
	v_cmp_lt_i32_e64 s[36:37], -1, v32
	v_lshlrev_b32_e32 v32, 1, v84
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v34, s[36:37], v32, v83
	v_ashrrev_i32_e32 v34, 2, v34
	v_cvt_f32_i32_e32 v36, v34
	v_sub_f32_e32 v29, v29, v41
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v36
	v_cmp_lt_i32_e64 s[36:37], -1, v34
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v34, s[36:37], v92, v32
	v_ashrrev_i32_e32 v34, 2, v34
	v_cvt_f32_i32_e32 v36, v34
	v_sub_f32_e32 v29, v29, v42
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v36
	v_cmp_lt_i32_e64 s[36:37], -1, v34
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v34, s[36:37], v91, v32
	v_ashrrev_i32_e32 v34, 2, v34
	v_cvt_f32_i32_e32 v36, v34
	v_sub_f32_e32 v29, v29, v43
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v36
	v_cmp_lt_i32_e64 s[36:37], -1, v34
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v32, s[36:37], v82, v32
	v_ashrrev_i32_e32 v32, 2, v32
	v_cvt_f32_i32_e32 v34, v32
	v_sub_f32_e32 v29, v29, v44
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v34
	v_mul_lo_u32 v34, v84, 3
	v_cmp_lt_i32_e64 s[36:37], -1, v32
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_sub_f32_e32 v29, v29, v45
	v_add_i32_e64 v32, s[36:37], v34, v83
	v_ashrrev_i32_e32 v32, 2, v32
	v_cvt_f32_i32_e32 v36, v32
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_cmp_lt_i32_e64 s[36:37], -1, v32
	v_min_legacy_f32_e32 v29, 0x437f0000, v36
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v32, s[36:37], v92, v34
	v_ashrrev_i32_e32 v32, 2, v32
	v_cvt_f32_i32_e32 v36, v32
	v_sub_f32_e32 v29, v29, v47
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v36
	v_cmp_lt_i32_e64 s[36:37], -1, v32
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v32, s[36:37], v91, v34
	v_ashrrev_i32_e32 v32, 2, v32
	v_cvt_f32_i32_e32 v36, v32
	v_sub_f32_e32 v29, v29, v48
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v36
	v_cmp_lt_i32_e64 s[36:37], -1, v32
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_add_i32_e64 v32, s[36:37], v82, v34
	v_ashrrev_i32_e32 v32, 2, v32
	v_cvt_f32_i32_e32 v34, v32
	v_sub_f32_e32 v29, v29, v49
	v_mul_f32_e32 v29, v29, v29
	v_cvt_u32_f32_e32 v59, v59
	v_add_f32_e32 v28, v29, v28
	v_min_legacy_f32_e32 v29, 0x437f0000, v34
	v_cmp_lt_i32_e64 s[36:37], -1, v32
	v_cvt_u32_f32_e32 v78, v78
	v_cndmask_b32_e64 v29, 0, v29, s[36:37]
	v_sub_f32_e32 v29, v29, v50
	v_mul_f32_e32 v29, v29, v29
	v_add_f32_e32 v28, v29, v28
	v_lshlrev_b32_e32 v29, 1, v58
	v_lshrrev_b32_e32 v32, 6, v58
	v_lshlrev_b32_e32 v34, 1, v59
	v_lshrrev_b32_e32 v36, 6, v59
	v_or_b32_e32 v32, v29, v32
	v_or_b32_e32 v34, v34, v36
	v_lshlrev_b32_e32 v36, 1, v78
	v_lshrrev_b32_e32 v37, 6, v78
	v_or_b32_e32 v36, v36, v37
	v_cvt_f32_i32_e32 v37, v32
	v_sub_i32_e64 v34, s[36:37], v34, v32
	v_sub_i32_e64 v36, s[36:37], v36, v32
	v_lshlrev_b32_e32 v32, 2, v32
	v_or_b32_e32 v32, 2, v32
	v_min_legacy_f32_e32 v37, 0x437f0000, v37
	v_cmp_lt_i32_e64 s[36:37], -1, v29
	v_cndmask_b32_e64 v29, 0, v37, s[36:37]
	v_add_i32_e64 v37, s[36:37], v32, v36
	v_ashrrev_i32_e32 v39, 2, v37
	v_cvt_f32_i32_e32 v41, v39
	v_sub_f32_e32 v22, v29, v22
	v_mul_f32_e32 v22, v22, v22
	v_add_f32_e32 v22, v22, v28
	v_min_legacy_f32_e32 v28, 0x437f0000, v41
	v_cmp_lt_i32_e64 s[36:37], -1, v39
	v_lshlrev_b32_e32 v29, 1, v36
	v_cndmask_b32_e64 v28, 0, v28, s[36:37]
	v_add_i32_e64 v29, s[36:37], v29, v32
	v_ashrrev_i32_e32 v39, 2, v29
	v_cvt_f32_i32_e32 v41, v39
	v_sub_f32_e32 v23, v28, v23
	v_mul_lo_u32 v28, v36, 3
	v_mul_f32_e32 v23, v23, v23
	v_add_f32_e32 v22, v23, v22
	v_min_legacy_f32_e32 v23, 0x437f0000, v41
	v_cmp_lt_i32_e64 s[36:37], -1, v39
	v_cndmask_b32_e64 v23, 0, v23, s[36:37]
	v_add_i32_e64 v28, s[36:37], v28, v32
	v_ashrrev_i32_e32 v36, 2, v28
	v_cvt_f32_i32_e32 v39, v36
	v_sub_f32_e32 v23, v23, v25
	v_mul_f32_e32 v23, v23, v23
	v_add_f32_e32 v22, v23, v22
	v_min_legacy_f32_e32 v23, 0x437f0000, v39
	v_cmp_lt_i32_e64 s[36:37], -1, v36
	v_cndmask_b32_e64 v23, 0, v23, s[36:37]
	v_add_i32_e64 v25, s[36:37], v32, v34
	v_ashrrev_i32_e32 v25, 2, v25
	v_cvt_f32_i32_e32 v36, v25
	v_sub_f32_e32 v23, v23, v27
	v_mul_f32_e32 v23, v23, v23
	v_add_f32_e32 v22, v23, v22
	v_min_legacy_f32_e32 v23, 0x437f0000, v36
	v_cmp_lt_i32_e64 s[36:37], -1, v25
	v_cndmask_b32_e64 v23, 0, v23, s[36:37]
	v_add_i32_e64 v25, s[36:37], v37, v34
	v_ashrrev_i32_e32 v25, 2, v25
	v_cvt_f32_i32_e32 v27, v25
	v_sub_f32_e32 v23, v23, v30
	v_mul_f32_e32 v23, v23, v23
	v_add_f32_e32 v22, v23, v22
	v_min_legacy_f32_e32 v23, 0x437f0000, v27
	v_cmp_lt_i32_e64 s[36:37], -1, v25
	v_cndmask_b32_e64 v23, 0, v23, s[36:37]
	v_add_i32_e64 v25, s[36:37], v29, v34
	v_ashrrev_i32_e32 v25, 2, v25
	v_cvt_f32_i32_e32 v27, v25
	v_sub_f32_e32 v23, v23, v31
	v_mul_f32_e32 v23, v23, v23
	v_add_f32_e32 v22, v23, v22
	v_min_legacy_f32_e32 v23, 0x437f0000, v27
	v_cmp_lt_i32_e64 s[36:37], -1, v25
	v_cndmask_b32_e64 v23, 0, v23, s[36:37]
	v_add_i32_e64 v25, s[36:37], v28, v34
	v_ashrrev_i32_e32 v25, 2, v25
	v_cvt_f32_i32_e32 v27, v25
	v_sub_f32_e32 v23, v23, v33
	v_mul_f32_e32 v23, v23, v23
	v_add_f32_e32 v22, v23, v22
	v_min_legacy_f32_e32 v23, 0x437f0000, v27
	v_cmp_lt_i32_e64 s[36:37], -1, v25
	v_lshlrev_b32_e32 v25, 1, v34
	v_cndmask_b32_e64 v23, 0, v23, s[36:37]
	v_add_i32_e64 v27, s[36:37], v25, v32
	v_ashrrev_i32_e32 v27, 2, v27
	v_cvt_f32_i32_e32 v30, v27
	v_sub_f32_e32 v23, v23, v35
	v_mul_f32_e32 v23, v23, v23
	v_add_f32_e32 v22, v23, v22
	v_min_legacy_f32_e32 v23, 0x437f0000, v30
	v_cmp_lt_i32_e64 s[36:37], -1, v27
	v_cndmask_b32_e64 v23, 0, v23, s[36:37]
	v_add_i32_e64 v27, s[36:37], v37, v25
	v_ashrrev_i32_e32 v27, 2, v27
	v_cvt_f32_i32_e32 v30, v27
	v_sub_f32_e32 v14, v23, v14
	v_mul_f32_e32 v14, v14, v14
	v_add_f32_e32 v14, v14, v22
	v_min_legacy_f32_e32 v22, 0x437f0000, v30
	v_cmp_lt_i32_e64 s[36:37], -1, v27
	v_cndmask_b32_e64 v22, 0, v22, s[36:37]
	v_add_i32_e64 v23, s[36:37], v29, v25
	v_ashrrev_i32_e32 v23, 2, v23
	v_cvt_f32_i32_e32 v27, v23
	v_sub_f32_e32 v22, v22, v38
	v_mul_f32_e32 v22, v22, v22
	v_add_f32_e32 v14, v22, v14
	v_min_legacy_f32_e32 v22, 0x437f0000, v27
	v_cmp_lt_i32_e64 s[36:37], -1, v23
	v_cndmask_b32_e64 v22, 0, v22, s[36:37]
	v_add_i32_e64 v23, s[36:37], v28, v25
	v_ashrrev_i32_e32 v23, 2, v23
	v_cvt_f32_i32_e32 v25, v23
	v_sub_f32_e32 v22, v22, v40
	v_mul_f32_e32 v22, v22, v22
	v_add_f32_e32 v14, v22, v14
	v_min_legacy_f32_e32 v22, 0x437f0000, v25
	v_mul_lo_u32 v25, v34, 3
	v_cmp_lt_i32_e64 s[36:37], -1, v23
	v_cndmask_b32_e64 v22, 0, v22, s[36:37]
	v_sub_f32_e32 v13, v22, v13
	v_add_i32_e64 v23, s[36:37], v25, v32
	v_ashrrev_i32_e32 v23, 2, v23
	v_cvt_f32_i32_e32 v27, v23
	v_mul_f32_e32 v13, v13, v13
	v_add_f32_e32 v13, v13, v14
	v_cmp_lt_i32_e64 s[36:37], -1, v23
	v_min_legacy_f32_e32 v14, 0x437f0000, v27
	v_cndmask_b32_e64 v14, 0, v14, s[36:37]
	v_add_i32_e64 v22, s[36:37], v37, v25
	v_ashrrev_i32_e32 v22, 2, v22
	v_cvt_f32_i32_e32 v23, v22
	v_sub_f32_e32 v7, v14, v7
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v7, v7, v13
	v_min_legacy_f32_e32 v13, 0x437f0000, v23
	v_cmp_lt_i32_e64 s[36:37], -1, v22
	v_cndmask_b32_e64 v13, 0, v13, s[36:37]
	v_add_i32_e64 v14, s[36:37], v29, v25
	v_ashrrev_i32_e32 v14, 2, v14
	v_cvt_f32_i32_e32 v22, v14
	v_sub_f32_e32 v5, v13, v5
	v_mul_f32_e32 v5, v5, v5
	v_add_f32_e32 v5, v5, v7
	v_min_legacy_f32_e32 v7, 0x437f0000, v22
	v_cmp_lt_i32_e64 s[36:37], -1, v14
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_add_i32_e64 v13, s[36:37], v28, v25
	v_ashrrev_i32_e32 v13, 2, v13
	v_cvt_f32_i32_e32 v14, v13
	v_sub_f32_e32 v7, v7, v11
	v_mul_f32_e32 v7, v7, v7
	v_cvt_u32_f32_e32 v55, v55
	v_cvt_u32_f32_e32 v60, v60
	v_add_f32_e32 v5, v7, v5
	v_min_legacy_f32_e32 v7, 0x437f0000, v14
	v_cmp_lt_i32_e64 s[36:37], -1, v13
	v_cvt_u32_f32_e32 v79, v79
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_sub_f32_e32 v7, v7, v15
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v5, v7, v5
	v_lshlrev_b32_e32 v7, 2, v55
	v_lshrrev_b32_e32 v11, 4, v55
	v_lshlrev_b32_e32 v13, 2, v60
	v_lshrrev_b32_e32 v14, 4, v60
	v_or_b32_e32 v11, v7, v11
	v_or_b32_e32 v13, v13, v14
	v_lshlrev_b32_e32 v14, 2, v79
	v_lshrrev_b32_e32 v15, 4, v79
	v_or_b32_e32 v14, v14, v15
	v_cvt_f32_i32_e32 v15, v11
	v_sub_i32_e64 v13, s[36:37], v13, v11
	v_sub_i32_e64 v14, s[36:37], v14, v11
	v_lshlrev_b32_e32 v11, 2, v11
	v_or_b32_e32 v11, 2, v11
	v_min_legacy_f32_e32 v15, 0x437f0000, v15
	v_cmp_lt_i32_e64 s[36:37], -1, v7
	v_cndmask_b32_e64 v7, 0, v15, s[36:37]
	v_add_i32_e64 v15, s[36:37], v11, v14
	v_ashrrev_i32_e32 v22, 2, v15
	v_cvt_f32_i32_e32 v23, v22
	v_sub_f32_e32 v7, v7, v18
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v5, v7, v5
	v_min_legacy_f32_e32 v7, 0x437f0000, v23
	v_cmp_lt_i32_e64 s[36:37], -1, v22
	v_lshlrev_b32_e32 v18, 1, v14
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_add_i32_e64 v18, s[36:37], v18, v11
	v_ashrrev_i32_e32 v22, 2, v18
	v_cvt_f32_i32_e32 v23, v22
	v_mul_lo_u32 v14, v14, 3
	v_sub_f32_e32 v7, v7, v19
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v5, v7, v5
	v_min_legacy_f32_e32 v7, 0x437f0000, v23
	v_cmp_lt_i32_e64 s[36:37], -1, v22
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_add_i32_e64 v14, s[36:37], v14, v11
	v_ashrrev_i32_e32 v19, 2, v14
	v_cvt_f32_i32_e32 v22, v19
	v_sub_f32_e32 v7, v7, v20
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v5, v7, v5
	v_min_legacy_f32_e32 v7, 0x437f0000, v22
	v_cmp_lt_i32_e64 s[36:37], -1, v19
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_add_i32_e64 v19, s[36:37], v11, v13
	v_ashrrev_i32_e32 v19, 2, v19
	v_cvt_f32_i32_e32 v20, v19
	v_sub_f32_e32 v7, v7, v21
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v5, v7, v5
	v_min_legacy_f32_e32 v7, 0x437f0000, v20
	v_cmp_lt_i32_e64 s[36:37], -1, v19
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_add_i32_e64 v19, s[36:37], v15, v13
	v_ashrrev_i32_e32 v19, 2, v19
	v_cvt_f32_i32_e32 v20, v19
	v_sub_f32_e32 v7, v7, v24
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v5, v7, v5
	v_min_legacy_f32_e32 v7, 0x437f0000, v20
	v_cmp_lt_i32_e64 s[36:37], -1, v19
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_add_i32_e64 v19, s[36:37], v18, v13
	v_ashrrev_i32_e32 v19, 2, v19
	v_cvt_f32_i32_e32 v20, v19
	v_sub_f32_e32 v7, v7, v26
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v5, v7, v5
	v_min_legacy_f32_e32 v7, 0x437f0000, v20
	v_cmp_lt_i32_e64 s[36:37], -1, v19
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_add_i32_e64 v19, s[36:37], v14, v13
	v_ashrrev_i32_e32 v19, 2, v19
	v_cvt_f32_i32_e32 v20, v19
	v_sub_f32_e32 v7, v7, v12
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v5, v7, v5
	v_min_legacy_f32_e32 v7, 0x437f0000, v20
	v_cmp_lt_i32_e64 s[36:37], -1, v19
	v_lshlrev_b32_e32 v12, 1, v13
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_add_i32_e64 v19, s[36:37], v12, v11
	v_ashrrev_i32_e32 v19, 2, v19
	v_cvt_f32_i32_e32 v20, v19
	v_sub_f32_e32 v7, v7, v8
	v_mul_f32_e32 v7, v7, v7
	v_add_f32_e32 v5, v7, v5
	v_min_legacy_f32_e32 v7, 0x437f0000, v20
	v_cmp_lt_i32_e64 s[36:37], -1, v19
	v_cndmask_b32_e64 v7, 0, v7, s[36:37]
	v_add_i32_e64 v8, s[36:37], v15, v12
	v_ashrrev_i32_e32 v8, 2, v8
	v_cvt_f32_i32_e32 v19, v8
	v_sub_f32_e32 v4, v7, v4
	v_mul_f32_e32 v4, v4, v4
	v_add_f32_e32 v4, v4, v5
	v_min_legacy_f32_e32 v5, 0x437f0000, v19
	v_cmp_lt_i32_e64 s[36:37], -1, v8
	v_cndmask_b32_e64 v5, 0, v5, s[36:37]
	v_add_i32_e64 v7, s[36:37], v18, v12
	v_ashrrev_i32_e32 v7, 2, v7
	v_cvt_f32_i32_e32 v8, v7
	v_sub_f32_e32 v5, v5, v6
	v_mul_f32_e32 v5, v5, v5
	v_add_f32_e32 v4, v5, v4
	v_min_legacy_f32_e32 v5, 0x437f0000, v8
	v_cmp_lt_i32_e64 s[36:37], -1, v7
	v_cndmask_b32_e64 v5, 0, v5, s[36:37]
	v_add_i32_e64 v6, s[36:37], v14, v12
	v_ashrrev_i32_e32 v6, 2, v6
	v_cvt_f32_i32_e32 v7, v6
	v_sub_f32_e32 v5, v5, v10
	v_mul_f32_e32 v5, v5, v5
	v_add_f32_e32 v4, v5, v4
	v_min_legacy_f32_e32 v5, 0x437f0000, v7
	v_mul_lo_u32 v7, v13, 3
	v_cmp_lt_i32_e64 s[36:37], -1, v6
	v_cndmask_b32_e64 v5, 0, v5, s[36:37]
	v_sub_f32_e32 v5, v5, v9
	v_add_i32_e64 v6, s[36:37], v7, v11
	v_ashrrev_i32_e32 v6, 2, v6
	v_cvt_f32_i32_e32 v8, v6
	v_mul_f32_e32 v5, v5, v5
	v_add_f32_e32 v4, v5, v4
	v_cmp_lt_i32_e64 s[36:37], -1, v6
	v_min_legacy_f32_e32 v5, 0x437f0000, v8
	v_cndmask_b32_e64 v5, 0, v5, s[36:37]
	v_add_i32_e64 v6, s[36:37], v15, v7
	v_ashrrev_i32_e32 v6, 2, v6
	v_cvt_f32_i32_e32 v8, v6
	v_sub_f32_e32 v1, v5, v1
	v_mul_f32_e32 v1, v1, v1
	v_add_f32_e32 v1, v1, v4
	v_min_legacy_f32_e32 v4, 0x437f0000, v8
	v_cmp_lt_i32_e64 s[36:37], -1, v6
	v_cndmask_b32_e64 v4, 0, v4, s[36:37]
	v_add_i32_e64 v5, s[36:37], v18, v7
	v_ashrrev_i32_e32 v5, 2, v5
	v_cvt_f32_i32_e32 v6, v5
	v_sub_f32_e32 v2, v4, v2
	v_mul_f32_e32 v2, v2, v2
	v_add_f32_e32 v1, v2, v1
	v_min_legacy_f32_e32 v2, 0x437f0000, v6
	v_cmp_lt_i32_e64 s[36:37], -1, v5
	v_cndmask_b32_e64 v2, 0, v2, s[36:37]
	v_add_i32_e64 v4, s[36:37], v14, v7
	v_ashrrev_i32_e32 v4, 2, v4
	v_cvt_f32_i32_e32 v5, v4
	v_sub_f32_e32 v2, v2, v3
	v_mul_f32_e32 v2, v2, v2
	v_add_f32_e32 v1, v2, v1
	v_min_legacy_f32_e32 v2, 0x437f0000, v5
	v_cmp_lt_i32_e64 s[36:37], -1, v4
	v_min_f32_e32 v3, 0x4e6e6b28, v80
	v_cndmask_b32_e64 v2, 0, v2, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v81, v3
	v_cndmask_b32_e64 v3, v3, v81, s[36:37]
	v_cndmask_b32_e64 v4, 0, 1, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v86, v3
	v_cndmask_b32_e64 v3, v3, v86, s[36:37]
	v_cndmask_b32_e64 v4, v4, 2, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v87, v3
	v_cndmask_b32_e64 v3, v3, v87, s[36:37]
	v_cndmask_b32_e64 v4, v4, 3, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v88, v3
	v_cndmask_b32_e64 v3, v3, v88, s[36:37]
	v_mov_b32_e32 v5, 0x10000
	v_cndmask_b32_e64 v4, v4, 4, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v89, v3
	v_cndmask_b32_e32 v5, 0, v5, vcc
	v_mov_b32_e32 v6, 0xb76a503c
	v_mov_b32_e32 v7, 0x2a1d1108
	v_cmp_gt_u32_e32 vcc, 4, v68
	v_mov_b32_e32 v11, 0x2f211812
	v_mov_b32_e32 v12, 0xd090502
	v_cndmask_b32_e64 v3, v3, v89, s[36:37]
	v_cndmask_b32_e32 v8, v6, v7, vcc
	v_lshlrev_b32_e32 v9, 3, v68
	v_cndmask_b32_e32 v13, v11, v12, vcc
	v_mul_f32_e32 v67, v67, v67
	v_cndmask_b32_e64 v4, v4, 5, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v90, v3
	v_lshrrev_b32_e32 v8, v9, v8
	v_lshrrev_b32_e32 v9, v9, v13
	v_add_f32_e32 v67, v67, v105
	v_cndmask_b32_e64 v3, v3, v90, s[36:37]
	v_cvt_f32_ubyte0_e32 v8, v8
	v_cvt_f32_ubyte0_e32 v9, v9
	v_cndmask_b32_e64 v4, v4, 6, s[36:37]
	v_cmp_lt_f32_e64 s[36:37], v67, v3
	v_sub_f32_e32 v10, v51, v8
	v_sub_f32_e32 v13, v51, v9
	v_cndmask_b32_e64 v4, v4, 7, s[36:37]
	v_cmp_lt_f32_e64 s[16:17], |v10|, |v13|
	v_mov_b32_e32 v13, 0x20000
	v_sub_f32_e32 v14, v52, v8
	v_sub_f32_e32 v15, v52, v9
	v_cmp_eq_u32_e32 vcc, 1, v63
	v_cndmask_b32_e64 v13, 0, v13, s[0:1]
	v_cmp_lt_f32_e64 s[0:1], |v14|, |v15|
	v_cndmask_b32_e32 v15, v68, v4, vcc
	v_cmp_gt_u32_e32 vcc, 4, v15
	v_cndmask_b32_e32 v19, v6, v7, vcc
	v_lshlrev_b32_e32 v15, 3, v15
	v_cndmask_b32_e32 v21, v11, v12, vcc
	v_lshrrev_b32_e32 v19, v15, v19
	v_lshrrev_b32_e32 v15, v15, v21
	v_cvt_f32_ubyte0_e32 v19, v19
	v_cvt_f32_ubyte0_e32 v15, v15
	v_sub_f32_e32 v20, v53, v19
	v_sub_f32_e32 v21, v53, v15
	v_sub_f32_e32 v22, v54, v19
	v_sub_f32_e32 v23, v54, v15
	v_sub_f32_e32 v26, v64, v19
	v_sub_f32_e32 v27, v64, v15
	v_sub_f32_e32 v19, v65, v19
	v_sub_f32_e32 v15, v65, v15
	v_mov_b32_e32 v28, 0x80
	v_cmp_lt_f32_e64 vcc, |v19|, |v15|
	v_cndmask_b32_e32 v15, 0, v28, vcc
	v_cmp_ne_u32_e32 vcc, 1, v63
	v_cndmask_b32_e32 v19, v68, v4, vcc
	v_cmp_gt_u32_e32 vcc, 4, v19
	v_cndmask_b32_e32 v29, v6, v7, vcc
	v_lshlrev_b32_e32 v19, 3, v19
	v_cndmask_b32_e32 v31, v11, v12, vcc
	v_lshrrev_b32_e32 v29, v19, v29
	v_lshrrev_b32_e32 v19, v19, v31
	v_cvt_f32_ubyte0_e32 v29, v29
	v_cvt_f32_ubyte0_e32 v19, v19
	v_sub_f32_e32 v30, v69, v29
	v_sub_f32_e32 v31, v69, v19
	v_mov_b32_e32 v32, 0x100
	v_cmp_lt_f32_e64 vcc, |v30|, |v31|
	v_cndmask_b32_e32 v30, 0, v32, vcc
	v_sub_f32_e32 v32, v73, v29
	v_sub_f32_e32 v33, v73, v19
	v_mov_b32_e32 v34, 0x200
	v_cmp_lt_f32_e64 vcc, |v32|, |v33|
	v_cndmask_b32_e32 v32, 0, v34, vcc
	v_cmp_gt_u32_e32 vcc, 4, v4
	v_cndmask_b32_e32 v6, v6, v7, vcc
	v_lshlrev_b32_e32 v7, 3, v4
	v_cndmask_b32_e32 v11, v11, v12, vcc
	v_lshrrev_b32_e32 v6, v7, v6
	v_lshrrev_b32_e32 v7, v7, v11
	v_cvt_f32_ubyte0_e32 v6, v6
	v_cvt_f32_ubyte0_e32 v7, v7
	v_sub_f32_e32 v34, v74, v6
	v_sub_f32_e32 v11, v74, v7
	v_mov_b32_e32 v12, 0x400
	v_cmp_lt_f32_e64 vcc, |v34|, |v11|
	v_sub_f32_e32 v35, v75, v6
	v_sub_f32_e32 v36, v75, v7
	v_cndmask_b32_e32 v11, 0, v12, vcc
	v_mov_b32_e32 v37, 0x800
	v_cmp_lt_f32_e64 vcc, |v35|, |v36|
	v_cndmask_b32_e32 v35, 0, v37, vcc
	v_sub_f32_e32 v37, v76, v29
	v_sub_f32_e32 v38, v76, v19
	v_mov_b32_e32 v39, 0x1000
	v_cmp_lt_f32_e64 vcc, |v37|, |v38|
	v_sub_f32_e32 v29, v70, v29
	v_sub_f32_e32 v19, v70, v19
	v_cndmask_b32_e32 v37, 0, v39, vcc
	v_mov_b32_e32 v39, 0x2000
	v_cmp_lt_f32_e64 vcc, |v29|, |v19|
	v_cndmask_b32_e32 v19, 0, v39, vcc
	v_sub_f32_e32 v39, v71, v6
	v_sub_f32_e32 v40, v71, v7
	v_cmp_lt_f32_e64 vcc, |v39|, |v40|
	v_bfrev_b32_e32 v40, 1
	v_cndmask_b32_e64 v14, 0, 2, s[0:1]
	v_cmp_lt_f32_e64 s[0:1], |v20|, |v21|
	v_bfrev_b32_e32 v34, 16
	v_cndmask_b32_e64 v29, 0, 2.0, s[14:15]
	v_mov_b32_e32 v41, 0x4000
	v_cndmask_b32_e64 v40, 0, v40, s[34:35]
	v_sub_f32_e32 v6, v66, v6
	v_sub_f32_e32 v7, v66, v7
	v_cndmask_b32_e64 v20, 0, 4, s[0:1]
	v_cmp_lt_f32_e64 s[0:1], |v22|, |v23|
	v_sub_f32_e32 v24, v61, v8
	v_sub_f32_e32 v25, v61, v9
	v_bfrev_b32_e32 v33, 32
	v_cndmask_b32_e64 v34, 0, v34, s[26:27]
	v_cndmask_b32_e32 v39, 0, v41, vcc
	v_cmp_lt_f32_e64 vcc, |v6|, |v7|
	v_or_b32_e32 v7, v29, v40
	v_cndmask_b32_e64 v22, 0, 8, s[0:1]
	v_cmp_lt_f32_e64 s[0:1], |v24|, |v25|
	v_mov_b32_e32 v25, 0x200000
	v_cndmask_b32_e64 v33, 0, v33, s[24:25]
	v_or_b32_e32 v7, v7, v34
	v_mov_b32_e32 v23, 0x100000
	v_cndmask_b32_e64 v25, 0, v25, s[8:9]
	v_or_b32_e32 v7, v7, v33
	v_cndmask_b32_e64 v23, 0, v23, s[6:7]
	v_sub_f32_e32 v8, v62, v8
	v_sub_f32_e32 v9, v62, v9
	v_or_b32_e32 v7, v7, v25
	v_cndmask_b32_e64 v24, 0, 16, s[0:1]
	v_cmp_lt_f32_e64 s[0:1], |v8|, |v9|
	v_or_b32_e32 v7, v7, v23
	v_cndmask_b32_e64 v8, 0, 32, s[0:1]
	v_cmp_lt_f32_e64 s[0:1], |v26|, |v27|
	v_mov_b32_e32 v27, 0x800000
	v_or_b32_e32 v7, v7, v13
	v_mov_b32_e32 v9, 0x400000
	v_cndmask_b32_e64 v27, 0, v27, s[12:13]
	v_or_b32_e32 v5, v7, v5
	v_mov_b32_e32 v21, 0x80000
	v_cndmask_b32_e64 v9, 0, v9, s[10:11]
	v_or_b32_e32 v5, v5, v27
	v_mov_b32_e32 v18, 0x40000
	v_cndmask_b32_e64 v21, 0, v21, s[4:5]
	v_or_b32_e32 v5, v5, v9
	v_cndmask_b32_e64 v18, 0, v18, s[2:3]
	v_bfrev_b32_e32 v38, 4
	v_or_b32_e32 v5, v5, v21
	v_bfrev_b32_e32 v36, 8
	v_cndmask_b32_e64 v38, 0, v38, s[30:31]
	v_or_b32_e32 v5, v5, v18
	v_bfrev_b32_e32 v31, 64
	v_cndmask_b32_e64 v36, 0, v36, s[28:29]
	v_or_b32_e32 v5, v5, v38
	v_mov_b32_e32 v28, 0x1000000
	v_cndmask_b32_e64 v31, 0, v31, s[22:23]
	v_or_b32_e32 v5, v5, v36
	v_cndmask_b32_e64 v28, 0, v28, s[20:21]
	v_mov_b32_e32 v41, 0x8000
	v_or_b32_e32 v5, v5, v31
	v_cndmask_b32_e32 v6, 0, v41, vcc
	v_or_b32_e32 v5, v5, v28
	v_or_b32_e32 v5, v5, v6
	v_or_b32_e32 v5, v5, v39
	v_or_b32_e32 v5, v5, v19
	v_or_b32_e32 v5, v5, v37
	v_or_b32_e32 v5, v5, v35
	v_or_b32_e32 v5, v5, v11
	v_or_b32_e32 v5, v5, v32
	v_or_b32_e32 v5, v5, v30
	v_cndmask_b32_e64 v26, 0, 64, s[0:1]
	v_or_b32_e32 v5, v5, v15
	v_or_b32_e32 v5, v5, v26
	v_or_b32_e32 v5, v5, v8
	v_sub_f32_e32 v0, v2, v0
	v_or_b32_e32 v5, v5, v24
	v_mul_f32_e32 v0, v0, v0
	v_or_b32_e32 v5, v5, v22
	v_add_f32_e32 v0, v0, v1
	v_cndmask_b32_e64 v1, v3, v67, s[36:37]
	v_lshlrev_b32_e32 v3, 2, v4
	v_or_b32_e32 v5, v5, v20
	v_lshlrev_b32_e32 v2, 5, v68
	v_or_b32_e32 v3, v46, v3
	v_or_b32_e32 v5, v5, v14
	v_or_b32_e32 v2, v3, v2
	v_lshlrev_b32_e32 v3, 25, v59
	v_lshlrev_b32_e32 v6, 13, v77
	v_bfe_u32 v13, v55, 3, 2
	v_bfe_u32 v14, v55, 1, 2
	v_lshlrev_b32_e32 v7, 6, v78
	v_or_b32_e32 v3, v6, v3
	v_lshlrev_b32_e32 v6, 30, v57
	v_add_i32_e32 v14, vcc, v13, v14
	v_or_b32_e32 v3, v3, v7
	v_and_b32_e32 v6, 0x80000000, v6
	v_lshlrev_b32_e32 v7, 25, v57
	v_mov_b32_e32 v15, 0xe000
	v_cmp_lt_u32_e32 vcc, 3, v14
	v_lshlrev_b32_e32 v4, 19, v60
	v_cndmask_b32_e32 v12, v12, v15, vcc
	v_lshlrev_b32_e32 v15, 1, v56
	v_or_b32_e32 v6, v7, v6
	v_or_b32_e32 v3, v3, v4
	v_and_b32_e32 v4, 1, v56
	v_lshlrev_b32_e32 v8, 18, v58
	v_or_b32_e32 v6, v6, v15
	v_cndmask_b32_e64 v10, 0, 1, s[16:17]
	v_and_b32_e32 v8, 0xff000000, v8
	v_lshlrev_b32_e32 v9, 22, v58
	v_or_b32_e32 v4, v6, v4
	v_or_b32_e32 v5, v5, v10
	v_and_b32_e32 v9, 0x800000, v9
	v_lshlrev_b32_e32 v10, 17, v58
	v_or_b32_e32 v4, v4, v8
	v_and_b32_e32 v10, 0x7e0000, v10
	v_lshlrev_b32_e32 v11, 11, v55
	v_or_b32_e32 v4, v4, v9
	v_and_b32_e32 v11, 0xffff0000, v11
	v_lshlrev_b32_e32 v14, 7, v55
	v_or_b32_e32 v4, v4, v10
	v_and_b32_e32 v14, 0x380, v14
	v_or_b32_e32 v4, v4, v11
	v_lshlrev_b32_e32 v13, 11, v13
	v_or_b32_e32 v4, v4, v14
	v_mul_f32_e32 v1, 0x40400000, v1
	v_or_b32_e32 v4, v4, v13
	v_add_f32_e32 v1, v72, v1
	v_or_b32_e32 v4, v4, v12
	v_or_b32_e32 v2, v2, v63
	v_or_b32_e32 v4, 2, v4
	v_cmp_lt_f32_e32 vcc, v0, v1
	v_cndmask_b32_e32 v0, v2, v4, vcc
	v_or_b32_e32 v3, v3, v79
	v_alignbit_b32 v1, v0, v0, 8
	v_alignbit_b32 v0, v0, v0, 24
	s_mov_b32 s0, 0xff00ff
	v_bfi_b32 v0, s0, v0, v1
	v_cndmask_b32_e32 v1, v5, v3, vcc
	v_alignbit_b32 v2, v1, v1, 8
	v_alignbit_b32 v1, v1, v1, 24
	v_bfi_b32 v1, s0, v1, v2
	s_lshr_b32 s0, s33, 23
	s_and_b32 s0, s0, 0x1f8
	v_subrev_i32_e32 v2, vcc, s0, v17
	v_mul_lo_u32 v2, v2, s47
	s_lshr_b32 s0, s33, 17
	s_and_b32 s0, s0, 0x1f8
	v_subrev_i32_e32 v3, vcc, s0, v16
	v_add_i32_e32 v2, vcc, v3, v2
	v_mov_b32_e32 v3, 0
	v_lshl_b64 v[2:3], v[2:3], 3
	s_mov_b32 s47, 0xf000
	buffer_store_dwordx2 v[0:1], v[2:3], s[44:47], 0 addr64
.LBB0_8:                                ; %cleanup
	s_endpgm
.Lfunc_end0:
	.size	nucleo, .Lfunc_end0-nucleo
                                        ; -- End function
	.set nucleo.num_vgpr, 128
	.set nucleo.num_agpr, 0
	.set nucleo.numbered_sgpr, 52
	.set nucleo.num_named_barrier, 0
	.set nucleo.private_seg_size, 0
	.set nucleo.uses_vcc, 1
	.set nucleo.uses_flat_scratch, 0
	.set nucleo.has_dyn_sized_stack, 0
	.set nucleo.has_recursion, 0
	.set nucleo.has_indirect_call, 0
	.section	.AMDGPU.csdata,"",@progbits
; Kernel info:
; codeLenInByte = 21172
; TotalNumSgprs: 54
; NumVgprs: 128
; ScratchSize: 0
; MemoryBound: 0
; FloatMode: 240
; IeeeMode: 0
; LDSByteSize: 0 bytes/workgroup (compile time only)
; SGPRBlocks: 6
; VGPRBlocks: 31
; NumSGPRsForWavesPerEU: 54
; NumVGPRsForWavesPerEU: 128
; Occupancy: 2
; WaveLimiterHint : 0
; COMPUTE_PGM_RSRC2:SCRATCH_EN: 0
; COMPUTE_PGM_RSRC2:USER_SGPR: 0
; COMPUTE_PGM_RSRC2:TRAP_HANDLER: 0
; COMPUTE_PGM_RSRC2:TGID_X_EN: 0
; COMPUTE_PGM_RSRC2:TGID_Y_EN: 0
; COMPUTE_PGM_RSRC2:TGID_Z_EN: 0
; COMPUTE_PGM_RSRC2:TIDIG_COMP_CNT: 0
	.section	.AMDGPU.gpr_maximums,"",@progbits
	.set amdgpu.max_num_vgpr, 0
	.set amdgpu.max_num_agpr, 0
	.set amdgpu.max_num_sgpr, 0
	.set amdgpu.max_num_named_barrier, 0
	.section	.AMDGPU.csdata,"",@progbits
	.ident	"clang version 22.1.8"
	.section	".note.GNU-stack","",@progbits
	.amd_amdgpu_isa "amdgcn-amd-amdpal--gfx701"
	.amdgpu_pal_metadata
---
amdpal.pipelines:
  - .hardware_stages:
      .cs:
        .entry_point:    _amdgpu_cs_main
        .entry_point_symbol: nucleo
        .scratch_memory_size: 0
        .sgpr_count:     0x36
        .vgpr_count:     0x80
    .registers:
      '0x2e12 (COMPUTE_PGM_RSRC1)': 0x2f019f
      '0x2e13 (COMPUTE_PGM_RSRC2)': 0
...
	.end_amdgpu_pal_metadata
