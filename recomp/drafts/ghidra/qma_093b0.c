/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_1ed0 at 174e:1ed0
 * Census entries: 0F5E:1ED0
 */


undefined2 __cdecl16far FUN_174e_1ed0(void)

{
  int iVar1;
  bool bVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined2 unaff_SS;
  undefined2 uVar7;
  int local_28;
  int local_26;
  int local_24;
  int local_22;
  int local_1c;
  int local_18 [10];
  undefined2 local_4;
  
  uVar7 = 0x4fe3;
  FUN_1000_41b7(0x2e,(char *)s_stiletto_50ae_43ed + 2,local_18,unaff_SS);
  iVar1 = DAT_5057_0120 * 0x1e;
  iVar6 = 1;
  iVar5 = 0x19;
  FUN_1af5_0a30(1,0x19,0,uVar7);
  iVar3 = FUN_174e_0573(0x12);
  local_24 = (iVar3 % 3) * 3;
  local_22 = FUN_174e_0573(0x14);
  local_22 = local_22 / DAT_5057_0120;
  local_1c = 6;
  bVar2 = true;
  local_28 = 0;
  do {
    local_22 = local_22 + 1;
    if (iVar1 + 10 <= local_28) {
      return 0;
    }
    for (local_26 = 0; local_26 < local_22; local_26 = local_26 + 1) {
      iVar3 = *(int *)(local_24 * 2 + 0x10) + iVar5;
      iVar4 = *(int *)(local_24 * 2 + 0x24) + iVar6;
      if ((((iVar3 == 0) || (iVar3 == 0x31)) || (iVar4 == 0)) || (iVar4 == 99)) {
        local_1c = local_18[local_1c];
        break;
      }
      if (((0 < iVar3) && (iVar3 < 0x32)) && ((0 < iVar4 && (iVar4 < 100)))) {
        if (DAT_5057_0120 < 10) {
          local_4 = 100;
        }
        else if (DAT_5057_0120 < 0x14) {
          local_4 = 200;
        }
        else {
          local_4 = 6000;
        }
        iVar5 = FUN_174e_0573(local_4);
        if ((iVar5 < 2) && (*(int *)((int)DAT_5057_0108 + iVar4 * 400 + iVar3 * 8 + 6) != 6)) {
          FUN_1d01_000d(iVar4,iVar3,DAT_5057_0120);
        }
        FUN_1af5_0a30(iVar4,iVar3,0);
      }
      local_28 = local_28 + 1;
      iVar5 = iVar3;
      iVar6 = iVar4;
    }
    bVar2 = !bVar2;
    if (bVar2) {
      local_24 = FUN_174e_0573(0x51);
      local_24 = local_24 % 9;
    }
    else {
      local_24 = local_1c;
    }
    local_22 = FUN_174e_0573(0x14);
    local_22 = local_22 / DAT_5057_0120;
    local_28 = local_28 + 1;
  } while( true );
}

