===== 0x180057110

undefined8 * FUN_180057110(undefined8 *param_1,longlong *param_2)

{
  int *piVar1;
  longlong *plVar2;
  char cVar3;
  longlong *plVar4;
  longlong *plVar5;
  code *pcVar6;
  undefined8 *puVar7;
  void *pvVar8;
  longlong lVar9;
  void *pvVar10;
  longlong local_108 [5];
  undefined4 local_e0;
  undefined3 uStack_dc;
  undefined1 local_d9;
  undefined8 local_d8;
  undefined8 local_d0;
  undefined8 local_c8;
  undefined8 *local_c0;
  char local_b8 [8];
  longlong local_b0;
  longlong local_a8;
  undefined8 *local_a0;
  undefined1 local_98;
  undefined1 local_90;
  undefined7 uStack_8f;
  undefined8 uStack_88;
  undefined8 local_80;
  ulonglong uStack_78;
  undefined8 local_70;
  char *local_68;
  char *local_60;
  longlong *local_58;
  undefined8 *local_50;
  char local_41 [33];
  
  local_41[1] = -2;
  local_41[2] = -1;
  local_41[3] = -1;
  local_41[4] = -1;
  local_41[5] = -1;
  local_41[6] = -1;
  local_41[7] = -1;
  local_41[8] = -1;
  param_1[2] = 0;
  param_1[3] = 0;
  *param_1 = 0;
  param_1[1] = 0;
  local_58 = param_2;
  pvVar8 = (void *)FUN_18011a7d8(0x100);
  *param_1 = pvVar8;
  param_1[2] = 0xf8;
  param_1[3] = 0xff;
  memcpy(pvVar8,
         "Allows user to lock input lag to any number at any connection.\nIntended usage:\n1. Play with offline input lag at up to 200 ping.\n2. Increase input lag to 1 or 2 in offline games and at 5 bar connections(0-100 ping)\nto better match input lag on PS5."
         ,0xf8);
  *(undefined1 *)((longlong)pvVar8 + 0xf8) = 0;
  local_c0 = param_1 + 4;
  local_60 = (char *)(param_1 + 6);
  param_1[4] = 0;
  param_1[5] = 0;
  local_108[0] = 0;
  local_108[1] = 0;
  local_108[2] = 0;
  local_108[3] = 0xf;
  local_50 = param_1;
  FUN_180057540(local_60,local_108,0);
  puVar7 = local_50;
  plVar5 = local_58;
  *(undefined4 *)(local_50 + 0x10) = 0;
  if (local_58[1] == 0) {
    lVar9 = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(local_58[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    lVar9 = local_58[1];
  }
  local_50[4] = *local_58;
  plVar4 = (longlong *)local_50[5];
  local_50[5] = lVar9;
  if (plVar4 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar4 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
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
  local_d8 = 0;
  local_d0 = 7;
  local_c8 = 0xf;
  local_e0 = 0x62616e45;
  uStack_dc = 0x64656c;
  local_d9 = 0;
  FUN_180057540(local_b8,(longlong *)&local_e0,(ulonglong)*(byte *)(*plVar5 + 8));
  cVar3 = *local_60;
  *local_60 = local_b8[0];
  if (cVar3 != local_b8[0]) {
    if (local_b8[0] == '\0') {
      FUN_18007d3f0(puVar7[9],&local_68);
    }
    else {
      FUN_18007d3f0(puVar7[8],&local_68);
    }
  }
  local_41[0] = local_b8[0];
  local_68 = local_41;
  FUN_18007d3f0(puVar7[7],&local_68);
  puVar7 = local_50;
  *(undefined1 *)(local_50 + 10) = local_98;
  if (local_60 == local_b8) {
    local_50[0xf] = local_70;
    if (0xf < uStack_78) {
      pvVar10 = (void *)CONCAT71(uStack_8f,local_90);
      pvVar8 = pvVar10;
      if ((0xfff < uStack_78 + 1) &&
         (pvVar8 = *(void **)((longlong)pvVar10 + -8),
         0x1f < (ulonglong)((longlong)pvVar10 + (-8 - (longlong)pvVar8)))) goto LAB_180057466;
      free(pvVar8);
    }
  }
  else {
    plVar5 = local_50 + 0xb;
    if (0xf < (ulonglong)local_50[0xe]) {
      pvVar8 = (void *)*plVar5;
      pvVar10 = pvVar8;
      if ((0xfff < local_50[0xe] + 1) &&
         (pvVar10 = *(void **)((longlong)pvVar8 + -8),
         0x1f < (ulonglong)((longlong)pvVar8 + (-8 - (longlong)pvVar10)))) {
LAB_180057466:
                    /* WARNING: Does not return */
        pcVar6 = (code *)invalidInstructionException();
        (*pcVar6)();
      }
      free(pvVar10);
    }
    puVar7[0xd] = local_80;
    puVar7[0xe] = uStack_78;
    *plVar5 = CONCAT71(uStack_8f,local_90);
    puVar7[0xc] = uStack_88;
    puVar7[0xf] = local_70;
  }
  local_80 = 0;
  uStack_78 = 0xf;
  local_90 = 0;
  thunk_FUN_18007c930((longlong)local_a0);
  thunk_FUN_18007c930(local_a8);
  thunk_FUN_18007c930(local_b0);
  FUN_18007db00((undefined8 *)local_b8,FUN_180057ab0,FUN_180057b00,&PTR_FUN_180122eb8);
  local_a0 = puVar7;
  FUN_18007d870(puVar7[8]);
  FUN_18007d0c0(local_50[8],(longlong)local_b8,0,0);
  FUN_18007db00((undefined8 *)local_b8,FUN_180057c60,FUN_180057cb0,&PTR_FUN_180122ed0);
  local_a0 = local_50;
  FUN_18007d870(local_50[9]);
  FUN_18007d0c0(local_50[9],(longlong)local_b8,0,0);
  puVar7 = local_50;
  *(undefined4 *)(local_50 + 0x10) = *(undefined4 *)(*local_58 + 0x28);
  plVar5 = (longlong *)local_58[1];
  if (plVar5 != (longlong *)0x0) {
    LOCK();
    plVar4 = plVar5 + 1;
    *(int *)plVar4 = (int)*plVar4 + -1;
    UNLOCK();
    if ((int)*plVar4 == 0) {
      (**(code **)*plVar5)(plVar5);
      LOCK();
      piVar1 = (int *)((longlong)plVar5 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar5 + 8))(plVar5);
      }
    }
  }
  return puVar7;
}


