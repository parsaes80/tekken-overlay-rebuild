===== 0x180069d80

void FUN_180069d80(longlong *param_1)

{
  ulonglong _Size;
  code *pcVar1;
  longlong lVar2;
  longlong lVar3;
  char *pcVar4;
  void *pvVar5;
  longlong *_Dst;
  undefined8 uVar6;
  longlong *plVar7;
  undefined8 *local_290 [15];
  ulonglong local_218 [7];
  undefined8 *local_1e0;
  undefined8 *local_1d8;
  undefined8 uStack_1d0;
  undefined8 local_1c8;
  undefined4 local_1b8 [2];
  void *local_1b0;
  undefined8 uStack_1a8;
  code *local_1a0;
  longlong *local_198;
  char *local_190;
  undefined8 uStack_188;
  undefined8 local_180;
  ulonglong uStack_178;
  undefined4 local_170;
  void *local_168;
  undefined8 uStack_160;
  undefined8 local_158;
  ulonglong local_150;
  char *local_148;
  undefined8 uStack_140;
  undefined8 local_138;
  ulonglong uStack_130;
  undefined4 local_128;
  void *local_120;
  undefined8 uStack_118;
  undefined8 local_110;
  ulonglong local_108;
  char *local_100;
  undefined8 uStack_f8;
  undefined8 local_f0;
  ulonglong uStack_e8;
  undefined4 local_e0 [2];
  void *local_d8;
  undefined8 uStack_d0;
  undefined8 local_c8;
  ulonglong local_c0;
  char *local_b8;
  undefined8 uStack_b0;
  undefined8 local_a8;
  ulonglong uStack_a0;
  undefined4 local_98;
  void *local_90;
  undefined8 uStack_88;
  undefined8 local_80;
  ulonglong local_78;
  char *local_70;
  undefined8 uStack_68;
  undefined8 local_60;
  ulonglong uStack_58;
  undefined8 local_50 [4];
  
  local_50[0] = 0xfffffffffffffffe;
  lVar3 = *(longlong *)(DAT_18018bc60 + 0x48);
  if (lVar3 == 0) {
    lVar3 = **(longlong **)(*(longlong *)(DAT_18018bc60 + 0x38) + 0x60);
  }
  DAT_180171878 = *(float *)(lVar3 + 0x14) * 16.0;
  local_1b8[0] = 0;
  uStack_1a8 = 0;
  local_1a0 = (code *)0x3;
  local_198 = (longlong *)0xf;
  local_1b0 = (void *)0x776f4c;
  local_190 = (char *)0x0;
  uStack_188 = 0;
  local_180 = 0;
  uStack_178 = 0xf;
  local_170 = 1;
  uStack_160 = 0;
  local_158 = 6;
  local_150 = 0xf;
  local_168 = (void *)0x6d756964654d;
  local_148 = (char *)0x0;
  uStack_140 = 0;
  local_138 = 0;
  uStack_130 = 0xf;
  local_128 = 2;
  uStack_118 = 0;
  local_110 = 4;
  local_108 = 0xf;
  local_120 = (void *)0x68676948;
  local_100 = (char *)0x0;
  uStack_f8 = 0;
  local_f0 = 0;
  uStack_e8 = 0xf;
  local_e0[0] = 3;
  uStack_d0 = 0;
  local_c8 = 4;
  local_c0 = 0xf;
  local_d8 = (void *)0x63697045;
  local_b8 = (char *)0x0;
  uStack_b0 = 0;
  local_a8 = 0;
  uStack_a0 = 0xf;
  local_98 = 4;
  local_80 = 9;
  local_78 = 0xf;
  local_90 = (void *)0x6974616d656e6943;
  uStack_88 = 99;
  local_70 = (char *)0x0;
  uStack_68 = 0;
  local_60 = 0;
  uStack_58 = 0xf;
  local_218[0] = 0;
  local_218[1] = 0;
  local_218[2] = 0;
  local_1d8 = (undefined8 *)local_1b8;
  local_290[0] = local_50;
  FUN_1800211f0(local_218,5,&local_1d8,(longlong *)local_290);
  if (0xf < uStack_58) {
    pcVar4 = local_70;
    if ((0xfff < uStack_58 + 1) &&
       (pcVar4 = *(char **)(local_70 + -8), (char *)0x1f < local_70 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_60 = 0;
  uStack_58 = 0xf;
  local_70 = (char *)((ulonglong)local_70 & 0xffffffffffffff00);
  if (0xf < local_78) {
    pvVar5 = local_90;
    if ((0xfff < local_78 + 1) &&
       (pvVar5 = *(void **)((longlong)local_90 + -8),
       0x1f < (ulonglong)((longlong)local_90 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_80 = 0;
  local_78 = 0xf;
  local_90 = (void *)((ulonglong)local_90 & 0xffffffffffffff00);
  if (0xf < uStack_a0) {
    pcVar4 = local_b8;
    if ((0xfff < uStack_a0 + 1) &&
       (pcVar4 = *(char **)(local_b8 + -8), (char *)0x1f < local_b8 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_a8 = 0;
  uStack_a0 = 0xf;
  local_b8 = (char *)((ulonglong)local_b8 & 0xffffffffffffff00);
  if (0xf < local_c0) {
    pvVar5 = local_d8;
    if ((0xfff < local_c0 + 1) &&
       (pvVar5 = *(void **)((longlong)local_d8 + -8),
       0x1f < (ulonglong)((longlong)local_d8 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_c8 = 0;
  local_c0 = 0xf;
  local_d8 = (void *)((ulonglong)local_d8 & 0xffffffffffffff00);
  if (0xf < uStack_e8) {
    pcVar4 = local_100;
    if ((0xfff < uStack_e8 + 1) &&
       (pcVar4 = *(char **)(local_100 + -8), (char *)0x1f < local_100 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_f0 = 0;
  uStack_e8 = 0xf;
  local_100 = (char *)((ulonglong)local_100 & 0xffffffffffffff00);
  if (0xf < local_108) {
    pvVar5 = local_120;
    if ((0xfff < local_108 + 1) &&
       (pvVar5 = *(void **)((longlong)local_120 + -8),
       0x1f < (ulonglong)((longlong)local_120 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_110 = 0;
  local_108 = 0xf;
  local_120 = (void *)((ulonglong)local_120 & 0xffffffffffffff00);
  if (0xf < uStack_130) {
    pcVar4 = local_148;
    if ((0xfff < uStack_130 + 1) &&
       (pcVar4 = *(char **)(local_148 + -8), (char *)0x1f < local_148 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_138 = 0;
  uStack_130 = 0xf;
  local_148 = (char *)((ulonglong)local_148 & 0xffffffffffffff00);
  if (0xf < local_150) {
    pvVar5 = local_168;
    if ((0xfff < local_150 + 1) &&
       (pvVar5 = *(void **)((longlong)local_168 + -8),
       0x1f < (ulonglong)((longlong)local_168 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_158 = 0;
  local_150 = 0xf;
  local_168 = (void *)((ulonglong)local_168 & 0xffffffffffffff00);
  if (0xf < uStack_178) {
    pcVar4 = local_190;
    if ((0xfff < uStack_178 + 1) &&
       (pcVar4 = *(char **)(local_190 + -8), (char *)0x1f < local_190 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_180 = 0;
  uStack_178 = 0xf;
  local_190 = (char *)((ulonglong)local_190 & 0xffffffffffffff00);
  if (0xf < local_198) {
    pvVar5 = local_1b0;
    if ((0xfff < (longlong)local_198 + 1U) &&
       (pvVar5 = *(void **)((longlong)local_1b0 + -8),
       0x1f < (ulonglong)((longlong)local_1b0 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  FUN_1800796c0((undefined8 *)local_1b8,local_218,0);
  FUN_18001ec40(param_1 + 0x17,(undefined8 *)local_1b8);
  FUN_18001ede0((longlong)local_1b8);
  FUN_180079c20((longlong)(param_1 + 0x17),(uint)(*(int *)*param_1 != 0));
  *(float *)(param_1 + 0x1d) = DAT_180171878;
  *(undefined1 *)((longlong)param_1 + 0xec) = 1;
  plVar7 = (longlong *)param_1[0x17];
  FUN_18007db00((undefined8 *)local_1b8,&LAB_18006e3f0,FUN_18006e410,&PTR_LAB_1801234e0);
  local_1a0 = FUN_18006c800;
  local_198 = param_1;
  FUN_18007d0c0(*plVar7,(longlong)local_1b8,0,0);
  FUN_1800796c0((undefined8 *)local_1b8,local_218,0);
  FUN_18001ec40(param_1 + 0x26,(undefined8 *)local_1b8);
  FUN_18001ede0((longlong)local_1b8);
  FUN_180079c20((longlong)(param_1 + 0x26),(uint)(*(int *)(*param_1 + 0x10) != 0));
  *(float *)(param_1 + 0x2c) = DAT_180171878;
  *(undefined1 *)((longlong)param_1 + 0x164) = 1;
  plVar7 = (longlong *)param_1[0x26];
  FUN_18007db00((undefined8 *)local_1b8,&LAB_18006e3f0,FUN_18006e410,&PTR_LAB_1801234e0);
  local_1a0 = FUN_18006c830;
  local_198 = param_1;
  FUN_18007d0c0(*plVar7,(longlong)local_1b8,0,0);
  local_1b8[0] = 0;
  uStack_1a8 = 0;
  local_1a0 = (code *)0x4;
  local_198 = (longlong *)0xf;
  local_1b0 = (void *)0x656e6f4e;
  local_190 = (char *)0x0;
  uStack_188 = 0;
  local_180 = 0;
  uStack_178 = 0;
  local_190 = (char *)FUN_18011a7d8(0x80);
  local_180 = 0x77;
  uStack_178 = 0x7f;
  builtin_strncpy(local_190,
                  "Default. Global Illumination can be baked into Lightmaps but no technique will be used for Dynamic Global Illumination."
                  ,0x78);
  local_170 = 1;
  uStack_160 = 0;
  local_158 = 5;
  local_150 = 0xf;
  local_168 = (void *)0x6e656d754c;
  local_148 = (char *)0x0;
  uStack_140 = 0;
  local_138 = 0;
  uStack_130 = 0;
  pcVar4 = (char *)FUN_18011a7d8(0x100);
  local_138 = 0xf0;
  uStack_130 = 0xff;
  local_148 = pcVar4;
  memcpy(pcVar4,
         "Use Lumen Global Illumination for all lights, emissive materials casting light and SkyLight Occlusion.\nLumen is a Dynamic lighting system that\'s supposed to provide more realistic lighting.\nYou can read what it does and how it works online."
         ,0xf0);
  pcVar4[0xf0] = '\0';
  local_128 = 2;
  uStack_118 = 0;
  local_110 = 4;
  local_108 = 0xf;
  local_120 = (void *)0x49475353;
  local_f0 = 0;
  uStack_e8 = 0;
  local_100 = (char *)0x0;
  uStack_f8 = 0;
  local_100 = (char *)FUN_18011a7d8(0x60);
  local_f0 = 0x5f;
  uStack_e8 = 0x5f;
  builtin_strncpy(local_100,
                  "Standalone Screen Space Global Illumination. Low cost, but limited by screen space information."
                  ,0x60);
  local_1d8 = (undefined8 *)0x0;
  uStack_1d0 = 0;
  local_1c8 = 0;
  local_1e0 = (undefined8 *)local_1b8;
  local_290[0] = (undefined8 *)local_e0;
  FUN_1800211f0(&local_1d8,3,&local_1e0,(longlong *)local_290);
  FUN_1800796c0(local_290,(ulonglong *)&local_1d8,0);
  FUN_18001ec40(param_1 + 0x35,local_290);
  FUN_18001ede0((longlong)local_290);
  FUN_180009470((longlong *)&local_1d8);
  if (0xf < uStack_e8) {
    pcVar4 = local_100;
    if ((0xfff < uStack_e8 + 1) &&
       (pcVar4 = *(char **)(local_100 + -8), (char *)0x1f < local_100 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_f0 = 0;
  uStack_e8 = 0xf;
  local_100 = (char *)((ulonglong)local_100 & 0xffffffffffffff00);
  if (0xf < local_108) {
    pvVar5 = local_120;
    if ((0xfff < local_108 + 1) &&
       (pvVar5 = *(void **)((longlong)local_120 + -8),
       0x1f < (ulonglong)((longlong)local_120 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_110 = 0;
  local_108 = 0xf;
  local_120 = (void *)((ulonglong)local_120 & 0xffffffffffffff00);
  if (0xf < uStack_130) {
    pcVar4 = local_148;
    if ((0xfff < uStack_130 + 1) &&
       (pcVar4 = *(char **)(local_148 + -8), (char *)0x1f < local_148 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_138 = 0;
  uStack_130 = 0xf;
  local_148 = (char *)((ulonglong)local_148 & 0xffffffffffffff00);
  if (0xf < local_150) {
    pvVar5 = local_168;
    if ((0xfff < local_150 + 1) &&
       (pvVar5 = *(void **)((longlong)local_168 + -8),
       0x1f < (ulonglong)((longlong)local_168 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_158 = 0;
  local_150 = 0xf;
  local_168 = (void *)((ulonglong)local_168 & 0xffffffffffffff00);
  if (0xf < uStack_178) {
    pcVar4 = local_190;
    if ((0xfff < uStack_178 + 1) &&
       (pcVar4 = *(char **)(local_190 + -8), (char *)0x1f < local_190 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_180 = 0;
  uStack_178 = 0xf;
  local_190 = (char *)((ulonglong)local_190 & 0xffffffffffffff00);
  if (0xf < local_198) {
    pvVar5 = local_1b0;
    if ((0xfff < (longlong)local_198 + 1U) &&
       (pvVar5 = *(void **)((longlong)local_1b0 + -8),
       0x1f < (ulonglong)((longlong)local_1b0 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  FUN_180079c20((longlong)(param_1 + 0x35),(uint)(*(int *)(*param_1 + 0x20) != 0));
  *(float *)(param_1 + 0x3b) = DAT_180171878;
  *(undefined1 *)((longlong)param_1 + 0x1dc) = 1;
  plVar7 = (longlong *)param_1[0x35];
  FUN_18007db00((undefined8 *)local_1b8,&LAB_18006e3f0,FUN_18006e410,&PTR_LAB_1801234e0);
  local_1a0 = FUN_18006c860;
  local_198 = param_1;
  FUN_18007d0c0(*plVar7,(longlong)local_1b8,0,0);
  local_1b8[0] = 0;
  uStack_1a8 = 0;
  local_1a0 = (code *)0x4;
  local_198 = (longlong *)0xf;
  local_1b0 = (void *)0x656e6f4e;
  local_190 = (char *)0x0;
  uStack_188 = 0;
  local_180 = 0;
  uStack_178 = 0;
  pcVar4 = (char *)FUN_18011a7d8(0x90);
  local_180 = 0x83;
  uStack_178 = 0x8f;
  local_190 = pcVar4;
  memcpy(pcVar4,
         "Reflections can come from placed Reflection Captures, Planar Reflections and Skylight but no global reflection method will be used."
         ,0x83);
  pcVar4[0x83] = '\0';
  local_170 = 1;
  uStack_160 = 0;
  local_158 = 5;
  local_150 = 0xf;
  local_168 = (void *)0x6e656d754c;
  local_138 = 0;
  uStack_130 = 0;
  local_148 = (char *)0x0;
  uStack_140 = 0;
  pcVar4 = (char *)FUN_18011a7d8(0x150);
  local_138 = 0x143;
  uStack_130 = 0x14f;
  local_148 = pcVar4;
  memcpy(pcVar4,
         "Use Lumen Reflections, which supports Screen / Software / Hardware Ray Tracing together and integrates with Lumen Global Illumination for rough reflections and Global Illumination seen in reflections.Dynamic reflection system that\'s supposed to provide better reflections.\nYou can read what it does and how it works online."
         ,0x143);
  pcVar4[0x143] = '\0';
  local_128 = 2;
  uStack_118 = 0;
  local_110 = 3;
  local_108 = 0xf;
  local_120 = (void *)0x525353;
  local_f0 = 0;
  uStack_e8 = 0;
  local_100 = (char *)0x0;
  uStack_f8 = 0;
  local_100 = (char *)FUN_18011a7d8(0x70);
  local_f0 = 0x61;
  uStack_e8 = 0x6f;
  builtin_strncpy(local_100,
                  "Default. Standalone Screen Space Reflections. Low cost, but limited by screen space information.\n"
                  ,0x62);
  local_1d8 = (undefined8 *)0x0;
  uStack_1d0 = 0;
  local_1c8 = 0;
  local_1e0 = (undefined8 *)local_1b8;
  local_290[0] = (undefined8 *)local_e0;
  FUN_1800211f0(&local_1d8,3,&local_1e0,(longlong *)local_290);
  FUN_1800796c0(local_290,(ulonglong *)&local_1d8,0);
  FUN_18001ec40(param_1 + 0x44,local_290);
  FUN_18001ede0((longlong)local_290);
  FUN_180009470((longlong *)&local_1d8);
  if (0xf < uStack_e8) {
    pcVar4 = local_100;
    if ((0xfff < uStack_e8 + 1) &&
       (pcVar4 = *(char **)(local_100 + -8), (char *)0x1f < local_100 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_f0 = 0;
  uStack_e8 = 0xf;
  local_100 = (char *)((ulonglong)local_100 & 0xffffffffffffff00);
  if (0xf < local_108) {
    pvVar5 = local_120;
    if ((0xfff < local_108 + 1) &&
       (pvVar5 = *(void **)((longlong)local_120 + -8),
       0x1f < (ulonglong)((longlong)local_120 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_110 = 0;
  local_108 = 0xf;
  local_120 = (void *)((ulonglong)local_120 & 0xffffffffffffff00);
  if (0xf < uStack_130) {
    pcVar4 = local_148;
    if ((0xfff < uStack_130 + 1) &&
       (pcVar4 = *(char **)(local_148 + -8), (char *)0x1f < local_148 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_138 = 0;
  uStack_130 = 0xf;
  local_148 = (char *)((ulonglong)local_148 & 0xffffffffffffff00);
  if (0xf < local_150) {
    pvVar5 = local_168;
    if ((0xfff < local_150 + 1) &&
       (pvVar5 = *(void **)((longlong)local_168 + -8),
       0x1f < (ulonglong)((longlong)local_168 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_158 = 0;
  local_150 = 0xf;
  local_168 = (void *)((ulonglong)local_168 & 0xffffffffffffff00);
  if (0xf < uStack_178) {
    pcVar4 = local_190;
    if ((0xfff < uStack_178 + 1) &&
       (pcVar4 = *(char **)(local_190 + -8), (char *)0x1f < local_190 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_180 = 0;
  uStack_178 = 0xf;
  local_190 = (char *)((ulonglong)local_190 & 0xffffffffffffff00);
  if (0xf < local_198) {
    pvVar5 = local_1b0;
    if ((0xfff < (longlong)local_198 + 1U) &&
       (pvVar5 = *(void **)((longlong)local_1b0 + -8),
       0x1f < (ulonglong)((longlong)local_1b0 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  FUN_180079c20((longlong)(param_1 + 0x44),(uint)(*(int *)(*param_1 + 0x30) != 0));
  *(float *)(param_1 + 0x4a) = DAT_180171878;
  *(undefined1 *)((longlong)param_1 + 0x254) = 1;
  plVar7 = (longlong *)param_1[0x44];
  FUN_18007db00((undefined8 *)local_1b8,&LAB_18006e3f0,FUN_18006e410,&PTR_LAB_1801234e0);
  local_1a0 = FUN_18006c890;
  local_198 = param_1;
  FUN_18007d0c0(*plVar7,(longlong)local_1b8,0,0);
  local_1b8[0] = 0;
  uStack_1a8 = 0;
  local_1a0 = (code *)0x3;
  local_198 = (longlong *)0xf;
  local_1b0 = (void *)0x66664f;
  local_190 = (char *)0x0;
  uStack_188 = 0;
  local_180 = 0;
  uStack_178 = 0;
  local_190 = (char *)FUN_18011a7d8(0x20);
  local_180 = 0x16;
  uStack_178 = 0x1f;
  builtin_strncpy(local_190,"Disable Anti-aliasing.",0x17);
  local_170 = 1;
  uStack_160 = 0;
  local_158 = 4;
  local_150 = 0xf;
  local_168 = (void *)0x41415846;
  local_148 = (char *)0x0;
  uStack_140 = 0;
  local_138 = 0;
  uStack_130 = 0;
  local_148 = (char *)FUN_18011a7d8(0x20);
  local_138 = 0x1f;
  uStack_130 = 0x1f;
  builtin_strncpy(local_148,"Fast Approximate Anti-Aliasing.",0x20);
  local_128 = 2;
  uStack_118 = 0;
  local_110 = 3;
  local_108 = 0xf;
  local_120 = (void *)0x414154;
  local_100 = (char *)0x0;
  uStack_f8 = 0;
  local_f0 = 0;
  uStack_e8 = 0;
  local_100 = (char *)FUN_18011a7d8(0x20);
  local_f0 = 0x17;
  uStack_e8 = 0x1f;
  builtin_strncpy(local_100,"Temporal Anti-Aliasing.",0x18);
  local_e0[0] = 3;
  uStack_d0 = 0;
  local_c8 = 4;
  local_c0 = 0xf;
  local_d8 = (void *)0x4141534d;
  local_b8 = (char *)0x0;
  uStack_b0 = 0;
  local_a8 = 0;
  uStack_a0 = 0;
  local_b8 = (char *)FUN_18011a7d8(0x50);
  local_a8 = 0x4a;
  uStack_a0 = 0x4f;
  builtin_strncpy(local_b8,
                  "Multisample Anti-Aliasing. Only available on the desktop forward renderer.",0x4b)
  ;
  local_98 = 4;
  uStack_88 = 0;
  local_80 = 3;
  local_78 = 0xf;
  local_90 = (void *)0x525354;
  local_70 = (char *)0x0;
  uStack_68 = 0;
  local_60 = 0;
  uStack_58 = 0;
  local_70 = (char *)FUN_18011a7d8(0x20);
  local_60 = 0x1a;
  uStack_58 = 0x1f;
  builtin_strncpy(local_70,"Temporal Super-Resolution.",0x1b);
  local_1d8 = (undefined8 *)0x0;
  uStack_1d0 = 0;
  local_1c8 = 0;
  local_1e0 = (undefined8 *)local_1b8;
  local_290[0] = local_50;
  FUN_1800211f0(&local_1d8,5,&local_1e0,(longlong *)local_290);
  FUN_1800796c0(local_290,(ulonglong *)&local_1d8,0);
  FUN_18001ec40(param_1 + 0x53,local_290);
  FUN_18001ede0((longlong)local_290);
  FUN_180009470((longlong *)&local_1d8);
  if (0xf < uStack_58) {
    pcVar4 = local_70;
    if ((0xfff < uStack_58 + 1) &&
       (pcVar4 = *(char **)(local_70 + -8), (char *)0x1f < local_70 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_60 = 0;
  uStack_58 = 0xf;
  local_70 = (char *)((ulonglong)local_70 & 0xffffffffffffff00);
  if (0xf < local_78) {
    pvVar5 = local_90;
    if ((0xfff < local_78 + 1) &&
       (pvVar5 = *(void **)((longlong)local_90 + -8),
       0x1f < (ulonglong)((longlong)local_90 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_80 = 0;
  local_78 = 0xf;
  local_90 = (void *)((ulonglong)local_90 & 0xffffffffffffff00);
  if (0xf < uStack_a0) {
    pcVar4 = local_b8;
    if ((0xfff < uStack_a0 + 1) &&
       (pcVar4 = *(char **)(local_b8 + -8), (char *)0x1f < local_b8 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_a8 = 0;
  uStack_a0 = 0xf;
  local_b8 = (char *)((ulonglong)local_b8 & 0xffffffffffffff00);
  if (0xf < local_c0) {
    pvVar5 = local_d8;
    if ((0xfff < local_c0 + 1) &&
       (pvVar5 = *(void **)((longlong)local_d8 + -8),
       0x1f < (ulonglong)((longlong)local_d8 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_c8 = 0;
  local_c0 = 0xf;
  local_d8 = (void *)((ulonglong)local_d8 & 0xffffffffffffff00);
  if (0xf < uStack_e8) {
    pcVar4 = local_100;
    if ((0xfff < uStack_e8 + 1) &&
       (pcVar4 = *(char **)(local_100 + -8), (char *)0x1f < local_100 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_f0 = 0;
  uStack_e8 = 0xf;
  local_100 = (char *)((ulonglong)local_100 & 0xffffffffffffff00);
  if (0xf < local_108) {
    pvVar5 = local_120;
    if ((0xfff < local_108 + 1) &&
       (pvVar5 = *(void **)((longlong)local_120 + -8),
       0x1f < (ulonglong)((longlong)local_120 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_110 = 0;
  local_108 = 0xf;
  local_120 = (void *)((ulonglong)local_120 & 0xffffffffffffff00);
  if (0xf < uStack_130) {
    pcVar4 = local_148;
    if ((0xfff < uStack_130 + 1) &&
       (pcVar4 = *(char **)(local_148 + -8), (char *)0x1f < local_148 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_138 = 0;
  uStack_130 = 0xf;
  local_148 = (char *)((ulonglong)local_148 & 0xffffffffffffff00);
  if (0xf < local_150) {
    pvVar5 = local_168;
    if ((0xfff < local_150 + 1) &&
       (pvVar5 = *(void **)((longlong)local_168 + -8),
       0x1f < (ulonglong)((longlong)local_168 + (-8 - (longlong)pvVar5)))) goto LAB_18006b70e;
    free(pvVar5);
  }
  local_158 = 0;
  local_150 = 0xf;
  local_168 = (void *)((ulonglong)local_168 & 0xffffffffffffff00);
  if (0xf < uStack_178) {
    pcVar4 = local_190;
    if ((0xfff < uStack_178 + 1) &&
       (pcVar4 = *(char **)(local_190 + -8), (char *)0x1f < local_190 + (-8 - (longlong)pcVar4)))
    goto LAB_18006b70e;
    free(pcVar4);
  }
  local_180 = 0;
  uStack_178 = 0xf;
  local_190 = (char *)((ulonglong)local_190 & 0xffffffffffffff00);
  if (0xf < local_198) {
    pvVar5 = local_1b0;
    if ((0xfff < (longlong)local_198 + 1U) &&
       (pvVar5 = *(void **)((longlong)local_1b0 + -8),
       0x1f < (ulonglong)((longlong)local_1b0 + (-8 - (longlong)pvVar5)))) {
LAB_18006b70e:
                    /* WARNING: Does not return */
      pcVar1 = (code *)invalidInstructionException();
      (*pcVar1)();
    }
    free(pvVar5);
  }
  FUN_180079c20((longlong)(param_1 + 0x53),(uint)(*(int *)(*param_1 + 0x40) != 0));
  *(float *)(param_1 + 0x59) = DAT_180171878;
  *(undefined1 *)((longlong)param_1 + 0x2cc) = 1;
  plVar7 = (longlong *)param_1[0x53];
  FUN_18007db00((undefined8 *)local_1b8,&LAB_18006e3f0,FUN_18006e410,&PTR_LAB_1801234e0);
  local_1a0 = FUN_18006c8c0;
  uVar6 = 0;
  local_198 = param_1;
  FUN_18007d0c0(*plVar7,(longlong)local_1b8,0,0);
  lVar3 = *param_1;
  plVar7 = (longlong *)(lVar3 + 0x68);
  _Dst = param_1 + 0x62;
  if (_Dst != plVar7) {
    _Size = *(ulonglong *)(lVar3 + 0x78);
    if (0xf < *(ulonglong *)(lVar3 + 0x80)) {
      plVar7 = *(longlong **)(lVar3 + 0x68);
    }
    if ((ulonglong)param_1[0x65] < _Size) {
      FUN_180009d50(_Dst,_Size,uVar6,plVar7);
    }
    else {
      if (0xf < (ulonglong)param_1[0x65]) {
        _Dst = (longlong *)param_1[0x62];
      }
      param_1[100] = _Size;
      memmove(_Dst,plVar7,_Size);
      *(undefined1 *)((longlong)_Dst + _Size) = 0;
    }
  }
  lVar3 = *param_1;
  *(undefined1 *)(param_1 + 0x66) = *(undefined1 *)(lVar3 + 0x90);
  *(undefined1 *)((longlong)param_1 + 0x331) = *(undefined1 *)(lVar3 + 0xb0);
  *(undefined1 *)((longlong)param_1 + 0x332) = *(undefined1 *)(lVar3 + 0xd0);
  *(undefined1 *)((longlong)param_1 + 0x333) = *(undefined1 *)(lVar3 + 0xf0);
  *(undefined1 *)((longlong)param_1 + 0x334) = *(undefined1 *)(lVar3 + 0x110);
  lVar2 = *(longlong *)(lVar3 + 0x58);
  param_1[0x67] = *(longlong *)(lVar3 + 0x50);
  param_1[0x68] = lVar2;
  *(undefined1 *)(param_1 + 0x69) = *(undefined1 *)(lVar3 + 0x130);
  *(undefined1 *)((longlong)param_1 + 0x349) = *(undefined1 *)(lVar3 + 0x150);
  FUN_180009470((longlong *)local_218);
  return;
}


