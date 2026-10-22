===== 0x18007a890

void FUN_18007a890(longlong *param_1)

{
  char cVar1;
  char cVar2;
  char cVar3;
  float *pfVar4;
  ulonglong uVar5;
  longlong lVar6;
  undefined8 local_38;
  char local_2a;
  char local_29;
  undefined8 local_28;
  
  local_28 = 0xfffffffffffffffe;
  cVar1 = FUN_18007a680(*param_1);
  local_2a = cVar1;
  if (cVar1 == '\0') {
    FUN_1800c3d80(4,'\x01');
    pfVar4 = (float *)FUN_1800a8940();
    FUN_1800a8e40(0,*pfVar4 * 0.5);
  }
  uVar5 = FUN_1800d0760((byte *)"Enable custom FPS",(byte *)((longlong)param_1 + 0x14));
  if ((char)uVar5 != '\0') {
    FUN_18007a630((char *)*param_1,*(char *)((longlong)param_1 + 0x14));
  }
  cVar2 = FUN_18007a670((undefined1 *)*param_1);
  local_29 = cVar2;
  if (cVar2 == '\0') {
    FUN_1800c3d80(4,'\x01');
    pfVar4 = (float *)FUN_1800a8940();
    FUN_1800a8e40(0,*pfVar4 * 0.5);
  }
  lVar6 = *(longlong *)(DAT_18018bc60 + 0x48);
  if (lVar6 == 0) {
    lVar6 = **(longlong **)(*(longlong *)(DAT_18018bc60 + 0x38) + 0x60);
  }
  FUN_1800c6180(*(float *)(lVar6 + 0x14) * 6.0);
  FUN_1800da360((byte *)"##maxFPSInputInt",(double *)(param_1 + 2),0,0,0);
  FUN_1800c61e0();
  FUN_1800c6050(0.0,-1.0);
  local_38 = 0;
  cVar3 = FUN_1800cfa40((byte *)"Set FPS",&local_38);
  if (cVar3 != '\0') {
    FUN_18007a5e0((char *)*param_1,(float)(int)param_1[2]);
  }
  if (cVar2 == '\0') {
    FUN_1800c3e00();
    FUN_1800a9150(1);
  }
  if (cVar1 == '\0') {
    FUN_1800c3e00();
    FUN_1800a9150(1);
  }
  return;
}


