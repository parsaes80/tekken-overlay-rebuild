===== 0x180069270

longlong *
FUN_180069270(longlong *param_1,longlong *param_2,ulonglong *param_3,longlong *param_4,
             longlong *param_5,longlong *param_6,longlong *param_7,longlong *param_8)

{
  int *piVar1;
  longlong *plVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  longlong lVar7;
  undefined8 *puVar8;
  ulonglong uVar9;
  longlong *plVar10;
  undefined8 uVar11;
  undefined8 local_78;
  undefined8 uStack_70;
  undefined8 local_68;
  undefined8 local_60;
  
  local_60 = 0xfffffffffffffffe;
  param_1[0x14] = 0;
  param_1[0x15] = 0;
  param_1[0x12] = 0;
  param_1[0x13] = 0;
  param_1[0x10] = 0;
  param_1[0x11] = 0;
  param_1[0xe] = 0;
  param_1[0xf] = 0;
  param_1[0xc] = 0;
  param_1[0xd] = 0;
  param_1[10] = 0;
  param_1[0xb] = 0;
  param_1[8] = 0;
  param_1[9] = 0;
  param_1[6] = 0;
  param_1[7] = 0;
  param_1[4] = 0;
  param_1[5] = 0;
  param_1[2] = 0;
  param_1[3] = 0;
  *param_1 = 0;
  param_1[1] = 0;
  *(undefined4 *)(param_1 + 0x16) = 0;
  local_78 = 0;
  uStack_70 = (longlong *)0x0;
  local_68 = 0;
  FUN_1800796c0(param_1 + 0x17,&local_78,0);
  FUN_180009470(&local_78);
  local_78 = 0;
  uStack_70 = (longlong *)0x0;
  local_68 = 0;
  FUN_1800796c0(param_1 + 0x26,&local_78,0);
  FUN_180009470(&local_78);
  local_78 = 0;
  uStack_70 = (longlong *)0x0;
  local_68 = 0;
  FUN_1800796c0(param_1 + 0x35,&local_78,0);
  FUN_180009470(&local_78);
  local_78 = 0;
  uStack_70 = (longlong *)0x0;
  local_68 = 0;
  FUN_1800796c0(param_1 + 0x44,&local_78,0);
  FUN_180009470(&local_78);
  local_78 = 0;
  uStack_70 = (longlong *)0x0;
  local_68 = 0;
  uVar11 = 0;
  FUN_1800796c0(param_1 + 0x53,&local_78,0);
  FUN_180009470(&local_78);
  param_1[0x62] = 0;
  param_1[99] = 0;
  param_1[100] = 0;
  param_1[0x65] = 0xf;
  *(undefined4 *)(param_1 + 0x66) = 0;
  *(undefined1 *)((longlong)param_1 + 0x334) = 0;
  param_1[0x67] = 0;
  param_1[0x68] = 0;
  *(undefined2 *)(param_1 + 0x69) = 0;
  if (param_6[1] == 0) {
    lVar7 = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_6[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    lVar7 = param_6[1];
  }
  param_1[0xe] = *param_6;
  plVar10 = (longlong *)param_1[0xf];
  param_1[0xf] = lVar7;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  puVar8 = (undefined8 *)FUN_18011a7d8(0x78);
  puVar8[1] = 0x100000001;
  *puVar8 = std::
            _Ref_count_obj2<TekkenOverlayCommon::View::DefaultFontChangerView<TekkenOverlayCommon::BusinessLayer::DefaultFontChanger>_>
            ::vftable;
  FUN_18006dc50((char *)(puVar8 + 2),param_6);
  param_1[0x10] = (longlong)(puVar8 + 2);
  plVar10 = (longlong *)param_1[0x11];
  param_1[0x11] = (longlong)puVar8;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  if (param_2[1] == 0) {
    lVar7 = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_2[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    lVar7 = param_2[1];
  }
  *param_1 = *param_2;
  plVar10 = (longlong *)param_1[1];
  param_1[1] = lVar7;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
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
  param_1[4] = *param_3;
  plVar10 = (longlong *)param_1[5];
  param_1[5] = uVar9;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  puVar8 = (undefined8 *)FUN_18011a7d8(0x28);
  puVar8[1] = 0x100000001;
  *puVar8 = std::_Ref_count_obj2<TekkenOverlayCommon::View::FPSUnlockerView>::vftable;
  if (param_3[1] == 0) {
    uStack_70 = (longlong *)0x0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_3[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    uStack_70 = (longlong *)param_3[1];
  }
  local_78 = *param_3;
  FUN_18007a780(puVar8 + 2,&local_78);
  param_1[2] = (longlong)(puVar8 + 2);
  plVar10 = (longlong *)param_1[3];
  param_1[3] = (longlong)puVar8;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  if (param_4[1] == 0) {
    lVar7 = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_4[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    lVar7 = param_4[1];
  }
  param_1[6] = *param_4;
  plVar10 = (longlong *)param_1[7];
  param_1[7] = lVar7;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  puVar8 = (undefined8 *)FUN_18011a7d8(0xe8);
  puVar8[1] = 0x100000001;
  *puVar8 = std::_Ref_count_obj2<TekkenOverlayCommon::View::PerformanceStagesSettingsView>::vftable;
  FUN_18007b7f0(puVar8 + 2,param_4);
  param_1[8] = (longlong)(puVar8 + 2);
  plVar10 = (longlong *)param_1[9];
  param_1[9] = (longlong)puVar8;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  if (param_5[1] == 0) {
    lVar7 = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_5[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    lVar7 = param_5[1];
  }
  param_1[10] = *param_5;
  plVar10 = (longlong *)param_1[0xb];
  param_1[0xb] = lVar7;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  FUN_18003e630(&local_78,param_5);
  uVar3 = (undefined4)local_78;
  uVar4 = local_78._4_4_;
  uVar5 = (undefined4)uStack_70;
  uVar6 = uStack_70._4_4_;
  local_78 = 0;
  uStack_70 = (longlong *)0x0;
  plVar10 = (longlong *)param_1[0xd];
  *(undefined4 *)(param_1 + 0xc) = uVar3;
  *(undefined4 *)((longlong)param_1 + 100) = uVar4;
  *(undefined4 *)(param_1 + 0xd) = uVar5;
  *(undefined4 *)((longlong)param_1 + 0x6c) = uVar6;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  plVar10 = uStack_70;
  if (uStack_70 != (longlong *)0x0) {
    LOCK();
    plVar2 = uStack_70 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*uStack_70)(uStack_70);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  plVar10 = (longlong *)param_1[0xc];
  if ((ulonglong)plVar10[3] < 0x14) {
    FUN_180009d50(plVar10,0x14,uVar11,"Enable Interpolation");
  }
  else {
    plVar10[2] = 0x14;
    builtin_strncpy((char *)*plVar10,"Enable Interpolation",0x15);
  }
  uVar9 = DAT_180171868;
  lVar7 = param_1[0xc];
  plVar10 = (longlong *)(lVar7 + 0x20);
  if ((undefined8 **)plVar10 != &DAT_180171858) {
    puVar8 = &DAT_180171858;
    if (0xf < DAT_180171870) {
      puVar8 = DAT_180171858;
    }
    if (DAT_180171868 <= *(ulonglong *)(lVar7 + 0x38)) {
      if (0xf < *(ulonglong *)(lVar7 + 0x38)) {
        plVar10 = *(longlong **)(lVar7 + 0x20);
      }
      *(ulonglong *)(lVar7 + 0x30) = DAT_180171868;
      memmove(plVar10,puVar8,uVar9);
      *(undefined1 *)((longlong)plVar10 + uVar9) = 0;
      lVar7 = param_7[1];
      goto joined_r0x000180069895;
    }
    FUN_180009d50(plVar10,DAT_180171868,uVar11,puVar8);
  }
  lVar7 = param_7[1];
joined_r0x000180069895:
  if (lVar7 == 0) {
    lVar7 = 0;
  }
  else {
    LOCK();
    *(int *)(lVar7 + 8) = *(int *)(lVar7 + 8) + 1;
    UNLOCK();
    lVar7 = param_7[1];
  }
  param_1[0x12] = *param_7;
  plVar10 = (longlong *)param_1[0x13];
  param_1[0x13] = lVar7;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  if (param_8[1] == 0) {
    lVar7 = 0;
  }
  else {
    LOCK();
    piVar1 = (int *)(param_8[1] + 8);
    *piVar1 = *piVar1 + 1;
    UNLOCK();
    lVar7 = param_8[1];
  }
  param_1[0x14] = *param_8;
  plVar10 = (longlong *)param_1[0x15];
  param_1[0x15] = lVar7;
  if (plVar10 != (longlong *)0x0) {
    LOCK();
    plVar2 = plVar10 + 1;
    *(int *)plVar2 = (int)*plVar2 + -1;
    UNLOCK();
    if ((int)*plVar2 == 0) {
      (**(code **)*plVar10)(plVar10);
      LOCK();
      piVar1 = (int *)((longlong)plVar10 + 0xc);
      *piVar1 = *piVar1 + -1;
      UNLOCK();
      if (*piVar1 == 0) {
        (**(code **)(*plVar10 + 8))(plVar10);
      }
    }
  }
  FUN_180069d80(param_1);
  return param_1;
}


