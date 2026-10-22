===== 0x18001e560

longlong * FUN_18001e560(longlong *param_1,longlong *param_2,longlong param_3)

{
  int *piVar1;
  ulonglong *puVar2;
  longlong *plVar3;
  longlong *plVar4;
  longlong *plVar5;
  code *pcVar6;
  ulonglong uVar7;
  longlong lVar8;
  longlong lVar9;
  void *_Memory;
  void *pvVar10;
  size_t sVar11;
  ulonglong local_e8;
  void *pvStack_e0;
  undefined8 local_d8;
  undefined8 uStack_d0;
  undefined4 local_c8;
  undefined4 uStack_c4;
  undefined4 uStack_c0;
  undefined4 uStack_bc;
  undefined4 local_b8;
  undefined4 uStack_b4;
  undefined4 uStack_b0;
  undefined4 uStack_ac;
  undefined3 uStack_a8;
  undefined4 uStack_a5;
  undefined4 uStack_a1;
  undefined4 uStack_9d;
  ulonglong *local_70;
  longlong *local_68;
  longlong *local_60;
  void *local_58;
  undefined8 local_50;
  undefined8 local_48;
  ulonglong local_40;
  longlong *local_38;
  undefined8 local_30;
  
  local_30 = 0xfffffffffffffffe;
  local_70 = (ulonglong *)(param_1 + 2);
  *param_1 = 0;
  param_1[1] = 0;
  param_1[2] = 0;
  *(undefined1 *)(param_1 + 2) = 1;
  local_68 = param_1 + 0x12;
  param_1[3] = 0;
  param_1[4] = 0;
  param_1[5] = 0;
  param_1[6] = 0;
  param_1[7] = 0;
  param_1[8] = 0;
  param_1[9] = 0;
  param_1[10] = 0;
  param_1[0xb] = 0;
  param_1[0xc] = 0;
  param_1[0xd] = 0;
  param_1[0xe] = 0;
  param_1[0xf] = 0;
  param_1[0x10] = 0;
  *(undefined8 *)((longlong)param_1 + 0x87) = 0;
  local_e8 = 0;
  pvStack_e0 = (void *)0x0;
  local_d8 = 0;
  local_60 = param_2;
  local_38 = param_1;
  FUN_1800796c0(local_68,&local_e8,0);
  FUN_180009470((longlong *)&local_e8);
  param_1[0x21] = 0;
  param_1[0x22] = -0xe0000000001f001;
  *(uint *)(param_1 + 0x23) = *(uint *)(param_1 + 0x23) & 0xffff8000 | 0x7f0f;
  if (param_2[1] == 0) {
    lVar9 = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_2[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    lVar9 = param_2[1];
  }
  *param_1 = *param_2;
  plVar4 = (longlong *)param_1[1];
  param_1[1] = lVar9;
  if (plVar4 != (longlong *)0x0) {
    LOCK();
    plVar5 = plVar4 + 1;
    *(int *)plVar5 = (int)*plVar5 + -1;
    UNLOCK();
    if ((int)*plVar5 == 0) {
      (**(code **)*plVar4)(plVar4);
      LOCK();
      piVar1 = (int *)((longlong)plVar4 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar4 + 8))(plVar4);
      }
    }
  }
  lVar9 = *param_2;
  local_e8 = CONCAT71(local_e8._1_7_,*(undefined1 *)(lVar9 + 0x20));
  pvStack_e0 = (void *)0x0;
  local_d8 = 0;
  uStack_d0 = (longlong *)0x0;
  sVar11 = *(longlong *)(lVar9 + 0x30) - *(longlong *)(lVar9 + 0x28);
  if (sVar11 != 0) {
    uVar7 = *(longlong *)(lVar9 + 0x30) - *(longlong *)(lVar9 + 0x28) >> 4;
    if (uVar7 >> 0x3c != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_180005080();
    }
    if (uVar7 < 0x100) {
      pvVar10 = (void *)FUN_18011a7d8(sVar11);
    }
    else {
      lVar8 = FUN_18011a7d8(sVar11 + 0x27);
      pvVar10 = (void *)(lVar8 + 0x27U & 0xffffffffffffffe0);
      *(longlong *)((longlong)pvVar10 - 8) = lVar8;
    }
    uStack_d0 = (longlong *)(sVar11 + (longlong)pvVar10);
    sVar11 = *(longlong *)(lVar9 + 0x30) - (longlong)*(void **)(lVar9 + 0x28);
    pvStack_e0 = pvVar10;
    memmove(pvVar10,*(void **)(lVar9 + 0x28),sVar11);
    local_d8 = sVar11 + (longlong)pvVar10;
  }
  FUN_18007e9f0((longlong *)&local_58,(longlong)&local_e8,0x1010);
  FUN_18001eaf0(&local_e8,local_58);
  plVar4 = local_38;
  *(undefined1 *)local_70 = (undefined1)local_e8;
  if (local_70 == &local_e8) {
    if (pvStack_e0 != (void *)0x0) {
      pvVar10 = pvStack_e0;
      if ((0xfff < (ulonglong)((longlong)uStack_d0 - (longlong)pvStack_e0)) &&
         (pvVar10 = *(void **)((longlong)pvStack_e0 + -8),
         0x1f < (ulonglong)((longlong)pvStack_e0 + (-8 - (longlong)pvVar10)))) goto LAB_18001ea19;
      free(pvVar10);
    }
  }
  else {
    plVar5 = local_38 + 3;
    pvVar10 = (void *)*plVar5;
    if (pvVar10 != (void *)0x0) {
      _Memory = pvVar10;
      if ((0xfff < (ulonglong)(local_38[5] - (longlong)pvVar10)) &&
         (_Memory = *(void **)((longlong)pvVar10 + -8),
         0x1f < (ulonglong)((longlong)pvVar10 + (-8 - (longlong)_Memory)))) goto LAB_18001ea19;
      free(_Memory);
      *plVar5 = 0;
      plVar4[4] = 0;
      plVar4[5] = 0;
    }
    plVar4[3] = (longlong)pvStack_e0;
    plVar4[4] = local_d8;
    plVar4[5] = (longlong)uStack_d0;
  }
  local_e8 = CONCAT71(local_e8._1_7_,(char)plVar4[2]);
  pvStack_e0 = (void *)0x0;
  local_d8 = 0;
  uStack_d0 = (longlong *)0x0;
  sVar11 = plVar4[4] - plVar4[3];
  if (sVar11 != 0) {
    uVar7 = plVar4[4] - plVar4[3] >> 4;
    if (uVar7 >> 0x3c != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_180005080();
    }
    if (uVar7 < 0x100) {
      pvVar10 = (void *)FUN_18011a7d8(sVar11);
    }
    else {
      lVar9 = FUN_18011a7d8(sVar11 + 0x27);
      pvVar10 = (void *)(lVar9 + 0x27U & 0xffffffffffffffe0);
      *(longlong *)((longlong)pvVar10 - 8) = lVar9;
    }
    uStack_d0 = (longlong *)(sVar11 + (longlong)pvVar10);
    sVar11 = local_38[4] - local_38[3];
    pvStack_e0 = pvVar10;
    memmove(pvVar10,(void *)local_38[3],sVar11);
    local_d8 = sVar11 + (longlong)pvVar10;
  }
  FUN_18007e9f0((longlong *)&local_58,(longlong)&local_e8,0x1010);
  lVar9 = *(longlong *)((longlong)local_58 + 0x9b8);
  local_38[6] = lVar9;
  local_38[7] = DAT_18016e368 + lVar9;
  local_38[0x21] = param_3;
  local_48 = 10;
  local_40 = 0xf;
  local_58 = (void *)0x646f4d2077656956;
  local_50 = 0x7365;
  FUN_180079090(&local_e8,(longlong *)&local_58,(ulonglong *)&DAT_18016e498,1);
  FUN_18001ec40(local_68,&local_e8);
  FUN_18001ede0((longlong)&local_e8);
  plVar4 = local_38;
  if (0xf < local_40) {
    pvVar10 = local_58;
    if ((0xfff < local_40 + 1) &&
       (pvVar10 = *(void **)((longlong)local_58 + -8),
       0x1f < (ulonglong)((longlong)local_58 + (-8 - (longlong)pvVar10)))) {
LAB_18001ea19:
                    /* WARNING: Does not return */
      pcVar6 = (code *)invalidInstructionException();
      (*pcVar6)();
    }
    free(pvVar10);
  }
  plVar5 = (longlong *)plVar4[0x12];
  FUN_18007db00(&local_e8,FUN_180020a20,FUN_180020ab0,&PTR_FUN_180120820);
  uStack_d0 = plVar4;
  FUN_18007d870(*plVar5);
  FUN_18007d0c0(*plVar5,(longlong)&local_e8,0,0);
  plVar5 = local_38;
  puVar2 = (ulonglong *)(local_38 + 8);
  FUN_18001eed0((byte *)&local_e8,(uint *)local_38[7]);
  *puVar2 = local_e8;
  plVar5[9] = (longlong)pvStack_e0;
  *(undefined4 *)(plVar5 + 10) = (undefined4)local_d8;
  *(undefined4 *)((longlong)plVar5 + 0x54) = local_d8._4_4_;
  *(undefined4 *)(plVar5 + 0xb) = (undefined4)uStack_d0;
  *(undefined4 *)((longlong)plVar5 + 0x5c) = uStack_d0._4_4_;
  *(undefined4 *)(plVar5 + 0xc) = local_c8;
  *(undefined4 *)((longlong)plVar5 + 100) = uStack_c4;
  *(undefined4 *)(plVar5 + 0xd) = uStack_c0;
  *(undefined4 *)((longlong)plVar5 + 0x6c) = uStack_bc;
  *(undefined4 *)(plVar5 + 0xe) = local_b8;
  *(undefined4 *)((longlong)plVar5 + 0x74) = uStack_b4;
  *(undefined4 *)(plVar5 + 0xf) = uStack_b0;
  *(undefined4 *)((longlong)plVar5 + 0x7c) = uStack_ac;
  *(uint *)((longlong)plVar5 + 0x7f) = CONCAT31(uStack_a8,uStack_ac._3_1_);
  *(undefined4 *)((longlong)plVar5 + 0x83) = uStack_a5;
  *(undefined4 *)((longlong)plVar5 + 0x87) = uStack_a1;
  *(undefined4 *)((longlong)plVar5 + 0x8b) = uStack_9d;
  plVar4 = (longlong *)local_60[1];
  if (plVar4 != (longlong *)0x0) {
    LOCK();
    plVar3 = plVar4 + 1;
    *(int *)plVar3 = (int)*plVar3 + -1;
    UNLOCK();
    if ((int)*plVar3 == 0) {
      (**(code **)*plVar4)(plVar4);
      LOCK();
      piVar1 = (int *)((longlong)plVar4 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar4 + 8))(plVar4);
      }
    }
  }
  return plVar5;
}


