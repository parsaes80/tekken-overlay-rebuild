===== 0x1800778c0

void FUN_1800778c0(longlong param_1)

{
  char cVar1;
  char cVar2;
  longlong lVar3;
  ulonglong uVar4;
  longlong lVar5;
  undefined1 *puVar6;
  char local_1b;
  undefined1 local_1a;
  undefined1 local_19;
  char *local_18;
  
  uVar4 = FUN_1800d0760((byte *)"Enable",(byte *)(param_1 + 0x20));
  if ((char)uVar4 != '\0') {
    cVar1 = *(char *)(param_1 + 0x20);
    lVar3 = *(longlong *)(param_1 + 0x28);
    cVar2 = *(char *)(lVar3 + 8);
    *(char *)(lVar3 + 8) = cVar1;
    if (cVar2 != cVar1) {
      if (cVar1 == '\0') {
        lVar5 = *(longlong *)(lVar3 + 0x20);
        puVar6 = &local_19;
      }
      else {
        lVar5 = *(longlong *)(lVar3 + 0x18);
        puVar6 = &local_1a;
      }
      FUN_18007d3f0(lVar5,puVar6);
    }
    local_18 = &local_1b;
    local_1b = cVar1;
    FUN_18007d3f0(*(longlong *)(lVar3 + 0x10),&local_18);
  }
  return;
}


