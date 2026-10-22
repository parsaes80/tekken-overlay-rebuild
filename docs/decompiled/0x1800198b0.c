===== 0x1800198b0

undefined8 *
FUN_1800198b0(undefined8 *param_1,undefined8 *param_2,undefined8 *param_3,undefined8 *param_4)

{
  int *piVar1;
  longlong *plVar2;
  longlong *plVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined8 *puVar7;
  undefined8 *puVar8;
  undefined8 uVar9;
  undefined8 local_80 [3];
  code *local_68;
  undefined8 *local_60;
  undefined8 *local_58;
  undefined8 local_50;
  
  local_50 = 0xfffffffffffffffe;
  *param_1 = 0;
  param_1[1] = 0;
  puVar7 = FUN_18007d900();
  param_1[1] = puVar7;
  param_1[2] = 0;
  param_1[3] = 0;
  local_58 = param_1;
  puVar7 = FUN_18007d900();
  local_58[3] = puVar7;
  local_58[4] = 0;
  local_58[5] = 0;
  puVar7 = FUN_18007d900();
  local_58[5] = puVar7;
  local_58[6] = 0;
  local_58[7] = 0;
  puVar7 = FUN_18007d900();
  local_58[7] = puVar7;
  local_58[8] = 0;
  local_58[9] = 0;
  puVar7 = FUN_18007d900();
  local_58[9] = puVar7;
  local_58[10] = 0;
  local_58[0xb] = 0;
  local_58[0xc] = 0;
  puVar7 = FUN_18007d900();
  local_58[0xc] = puVar7;
  local_58[0xf] = 0;
  local_58[0x10] = 0;
  local_58[0xd] = 0;
  local_58[0xe] = 0;
  local_58[0x11] = 0;
  local_58[0x10] = 0xf;
  puVar7 = FUN_18007d900();
  local_58[0x11] = puVar7;
  local_58[0x12] = 0;
  local_58[0x13] = 0;
  local_58[0x14] = 0;
  local_58[0x15] = 0;
  puVar7 = FUN_18007d900();
  local_58[0x13] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x14] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x15] = puVar7;
  local_58[0x16] = 0;
  local_58[0x17] = 0;
  local_58[0x18] = 0;
  local_58[0x19] = 0;
  puVar7 = FUN_18007d900();
  local_58[0x17] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x18] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x19] = puVar7;
  local_58[0x1a] = 0;
  local_58[0x1b] = 0;
  local_58[0x1c] = 0;
  local_58[0x1d] = 0;
  puVar7 = FUN_18007d900();
  local_58[0x1b] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x1c] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x1d] = puVar7;
  local_58[0x1e] = 0;
  local_58[0x1f] = 0;
  local_58[0x20] = 0;
  local_58[0x21] = 0;
  puVar7 = FUN_18007d900();
  local_58[0x1f] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x20] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x21] = puVar7;
  local_58[0x22] = 0;
  local_58[0x23] = 0;
  local_58[0x24] = 0;
  local_58[0x25] = 0;
  puVar7 = FUN_18007d900();
  local_58[0x23] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x24] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x25] = puVar7;
  local_58[0x26] = 0;
  local_58[0x27] = 0;
  local_58[0x28] = 0;
  local_58[0x29] = 0;
  puVar7 = FUN_18007d900();
  local_58[0x27] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x28] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x29] = puVar7;
  local_58[0x2a] = 0;
  local_58[0x2b] = 0;
  local_58[0x2c] = 0;
  local_58[0x2d] = 0;
  puVar7 = FUN_18007d900();
  local_58[0x2b] = puVar7;
  puVar7 = FUN_18007d900();
  local_58[0x2c] = puVar7;
  puVar8 = FUN_18007d900();
  puVar7 = local_58;
  local_58[0x2d] = puVar8;
  local_58[0x2e] = 0;
  local_58[0x2f] = 0;
  local_58[0x30] = 0;
  local_58[0x31] = 0;
  local_58[0x32] = 0;
  local_58[0x33] = 0;
  local_58[0x34] = 0;
  local_58[0x35] = 0;
  local_58[0x36] = 0;
  local_58[0x37] = 0;
  local_58[0x38] = 0;
  if (param_2[1] == 0) {
    local_58[0x2e] = *param_2;
    local_58[0x2f] = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_2[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    plVar3 = (longlong *)local_58[0x2f];
    uVar4 = *(undefined4 *)((longlong)param_2 + 4);
    uVar5 = *(undefined4 *)(param_2 + 1);
    uVar6 = *(undefined4 *)((longlong)param_2 + 0xc);
    *(undefined4 *)(local_58 + 0x2e) = *(undefined4 *)param_2;
    *(undefined4 *)((longlong)local_58 + 0x174) = uVar4;
    *(undefined4 *)(local_58 + 0x2f) = uVar5;
    *(undefined4 *)((longlong)local_58 + 0x17c) = uVar6;
    if (plVar3 != (longlong *)0x0) {
      LOCK();
      plVar2 = plVar3 + 1;
      *(int *)plVar2 = (int)*plVar2 + -1;
      UNLOCK();
      if ((int)*plVar2 == 0) {
        (**(code **)*plVar3)(plVar3);
        LOCK();
        piVar1 = (int *)((longlong)plVar3 + 0xc);
        *piVar1 = *piVar1 + -1;
        UNLOCK();
        if (*piVar1 == 0) {
          (**(code **)(*plVar3 + 8))(plVar3);
        }
      }
    }
  }
  if (param_3[1] == 0) {
    uVar9 = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_3[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    uVar9 = param_3[1];
  }
  puVar7[0x30] = *param_3;
  plVar3 = (longlong *)puVar7[0x31];
  puVar7[0x31] = uVar9;
  if (plVar3 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar3 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar3)(plVar3);
      LOCK();
      piVar1 = (int *)((longlong)plVar3 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar3 + 8))(plVar3);
      }
    }
  }
  if (param_4[1] == 0) {
    uVar9 = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_4[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    uVar9 = param_4[1];
  }
  puVar7[0x32] = *param_4;
  plVar3 = (longlong *)puVar7[0x33];
  puVar7[0x33] = uVar9;
  if (plVar3 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar3 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar3)(plVar3);
      LOCK();
      piVar1 = (int *)((longlong)plVar3 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar3 + 8))(plVar3);
      }
    }
  }
  plVar3 = (longlong *)*param_2;
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = FUN_18001a980;
  local_60 = puVar7;
  FUN_18007d0c0(*plVar3,(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c180,FUN_18001c190,&PTR_LAB_180120698);
  local_68 = FUN_18001ab50;
  local_60 = local_58;
  FUN_18007d0c0(local_58[1],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c180,FUN_18001c190,&PTR_LAB_180120698);
  local_68 = FUN_18001ad60;
  local_60 = local_58;
  FUN_18007d0c0(local_58[3],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c180,FUN_18001c190,&PTR_LAB_1801206b0);
  local_68 = FUN_18001af60;
  local_60 = local_58;
  FUN_18007d0c0(local_58[5],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c180,FUN_18001c190,&PTR_LAB_1801206c8);
  local_68 = FUN_18001aff0;
  local_60 = local_58;
  FUN_18007d0c0(local_58[7],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c180,FUN_18001c190,&PTR_LAB_1801206e0);
  local_68 = FUN_18001b080;
  local_60 = local_58;
  FUN_18007d0c0(local_58[9],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c4b0,FUN_18001c4c0,&PTR_LAB_1801206f8);
  local_68 = FUN_18001b280;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0xc],(longlong)local_80,0,0);
  FUN_18007db00(local_80,FUN_18001c600,FUN_18001c6e0,&PTR_LAB_180120710);
  local_68 = FUN_18001b320;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x11],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = FUN_18001b570;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x14],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = (code *)&LAB_18001b600;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x18],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = (code *)&LAB_18001b610;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x19],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = FUN_18001b620;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x1c],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = FUN_18001b760;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x1d],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = FUN_18001b8a0;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x20],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = FUN_18001b930;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x21],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = FUN_18001b9c0;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x28],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180120680);
  local_68 = FUN_18001ba50;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x29],(longlong)local_80,0,0);
  FUN_18007db00(local_80,&LAB_18001cac0,FUN_18001cae0,&PTR_LAB_180120728);
  local_68 = (code *)&LAB_18001bae0;
  local_60 = local_58;
  FUN_18007d0c0(local_58[0x2b],(longlong)local_80,0,0);
  return local_58;
}


