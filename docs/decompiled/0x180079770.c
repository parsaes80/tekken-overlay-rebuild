===== 0x180079770

void FUN_180079770(undefined8 *param_1,longlong param_2,undefined8 param_3,float ****param_4)

{
  code *pcVar1;
  float ******ppppppfVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  longlong lVar5;
  byte *pbVar6;
  float *******pppppppfVar7;
  undefined8 *_Src;
  undefined8 uVar8;
  ulonglong uVar9;
  longlong lVar10;
  byte *pbVar11;
  float fVar12;
  float *****local_a8;
  undefined8 *local_a0;
  float ******local_98;
  undefined8 uStack_90;
  ulonglong local_88;
  ulonglong uStack_80;
  uint local_78;
  char local_71;
  undefined8 local_70;
  
  local_70 = 0xfffffffffffffffe;
  if (param_1[4] != 0) {
    FUN_1800e5fb0((char *)(param_1 + 2),param_2,param_3,param_4);
    FUN_1800c6050(0.0,-1.0);
  }
  lVar5 = (longlong)*(int *)(param_1 + 7);
  lVar10 = param_1[8];
  local_88 = 0;
  uStack_80 = 0;
  local_98 = (float ******)0x0;
  uStack_90 = 0;
  uVar9 = *(ulonglong *)(lVar10 + 0x18 + lVar5 * 0x48);
  if (*(ulonglong *)(lVar10 + 0x20 + lVar5 * 0x48) < 0x10) {
    _Src = (undefined8 *)(lVar10 + lVar5 * 0x48 + 8);
  }
  else {
    _Src = *(undefined8 **)(lVar10 + 8 + lVar5 * 0x48);
  }
  if ((longlong)uVar9 < 0) {
                    /* WARNING: Subroutine does not return */
    FUN_180004e20();
  }
  if (uVar9 < 0x10) {
    uStack_80 = 0xf;
    local_98 = (float ******)*_Src;
    uStack_90 = _Src[1];
    uVar4 = uVar9;
    local_88 = uVar9;
  }
  else {
    uVar4 = uVar9 | 0xf;
    uVar3 = 0x16;
    if (0x16 < uVar4) {
      uVar3 = uVar4;
    }
    if (uVar4 < 0xfff) {
      local_98 = (float ******)FUN_18011a7d8(uVar3 + 1);
    }
    else {
      ppppppfVar2 = (float ******)FUN_18011a7d8(uVar3 + 0x28);
      local_98 = (float ******)((longlong)ppppppfVar2 + 0x27U & 0xffffffffffffffe0);
      local_98[-1] = (float *****)ppppppfVar2;
    }
    uVar4 = uVar9 + 1;
    local_88 = uVar9;
    uStack_80 = uVar3;
    memcpy(local_98,_Src,uVar4);
  }
  FUN_1800c4920(param_1);
  if (*(char *)((longlong)param_1 + 0x34) == '\x01') {
    local_71 = 0;
    uVar9 = CONCAT71((int7)(uVar4 >> 8),1);
    FUN_1800c6180(*(float *)(param_1 + 6));
  }
  else {
    uVar9 = 0;
  }
  if (uStack_80 < 0x10) {
    uVar3 = param_1[0xe];
    pppppppfVar7 = &local_98;
  }
  else {
    uVar3 = param_1[0xe];
    pppppppfVar7 = (float *******)local_98;
  }
  if (uVar3 < 0x10) {
    pbVar6 = (byte *)(param_1 + 0xb);
  }
  else {
    pbVar6 = (byte *)param_1[0xb];
  }
  local_71 = (char)uVar9;
  uVar8 = 0;
  uVar3 = FUN_1800d1300(pbVar6,(byte *)pppppppfVar7,0);
  if ((char)uVar3 != '\0') {
    local_78 = (uint)uVar9;
    lVar10 = param_1[8];
    if (param_1[9] != lVar10) {
      lVar5 = 0x28;
      uVar9 = 0;
      do {
        uVar3 = (ulonglong)*(uint *)(param_1 + 7);
        pppppppfVar7 = (float *******)CONCAT71((int7)((ulonglong)pppppppfVar7 >> 8),uVar9 == uVar3);
        local_a8 = (float *****)0x0;
        if (*(ulonglong *)(lVar10 + -8 + lVar5) < 0x10) {
          pbVar6 = (byte *)(lVar10 + lVar5 + -0x20);
        }
        else {
          pbVar6 = *(byte **)(lVar10 + -0x20 + lVar5);
        }
        uVar8 = 0;
        param_4 = (float ****)&local_a8;
        uVar4 = FUN_1800d1bf0(pbVar6,uVar9 == uVar3,0,(float *)&local_a8);
        if ((char)uVar4 != '\0') {
          *(int *)(param_1 + 7) = (int)uVar9;
          local_a8 = (float *****)(param_1[8] + lVar5 + -0x28);
          pbVar6 = *(byte **)*param_1;
          pppppppfVar7 = (float *******)&local_a8;
          local_a0 = param_1;
          FUN_18007d3f0((longlong)pbVar6,&local_a8);
        }
        if (*(longlong *)(lVar10 + 0x10 + lVar5) != 0) {
          FUN_1800c6050(0.0,-1.0);
          if (*(ulonglong *)(lVar10 + 0x18 + lVar5) < 0x10) {
            pbVar11 = (byte *)(lVar10 + lVar5);
          }
          else {
            pbVar11 = *(byte **)(lVar10 + lVar5);
          }
          FUN_1800cee10("(?)",(longlong)pppppppfVar7,uVar8,param_4);
          pbVar6 = (byte *)0x0;
          uVar4 = FUN_1800b1720(0);
          if ((char)uVar4 != '\0') {
            FUN_1800c6490();
            fVar12 = (float)FUN_1800c4070();
            FUN_1800c3ef0(fVar12 * 35.0);
            pppppppfVar7 = (float *******)0x0;
            FUN_1800cee00(pbVar11,(byte *)0x0);
            FUN_1800c3f40();
            thunk_FUN_1800bfaa0(pbVar11,pppppppfVar7,uVar8,param_4);
            pbVar6 = pbVar11;
          }
        }
        if (uVar9 == uVar3) {
          FUN_1800c4280();
        }
        uVar9 = uVar9 + 1;
        lVar10 = param_1[8];
        uVar3 = (param_1[9] - lVar10 >> 3) * -0x71c71c71c71c71c7;
        lVar5 = lVar5 + 0x48;
      } while (uVar9 <= uVar3 && uVar3 - uVar9 != 0);
    }
    thunk_FUN_1800c6e10((ulonglong)pbVar6,pppppppfVar7,uVar8,param_4);
    uVar9 = (ulonglong)local_78;
  }
  local_71 = (char)uVar9;
  FUN_1800c4a00();
  if ((char)uVar9 != '\0') {
    FUN_1800c61e0();
  }
  if (0xf < uStack_80) {
    pppppppfVar7 = (float *******)local_98;
    if ((0xfff < uStack_80 + 1) &&
       (pppppppfVar7 = (float *******)local_98[-1],
       0x1f < (ulonglong)((longlong)local_98 + (-8 - (longlong)pppppppfVar7)))) {
                    /* WARNING: Does not return */
      pcVar1 = (code *)invalidInstructionException();
      (*pcVar1)();
    }
    free(pppppppfVar7);
  }
  return;
}


