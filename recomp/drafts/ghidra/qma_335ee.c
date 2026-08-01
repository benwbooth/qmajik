/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_40de at 3f51:40de
 * Census entries: 3761:40DE
 */


undefined2 FUN_3f51_40de(void)

{
  byte bVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  int iVar7;
  
  FUN_4625_1249(0xe,0x4fe3);
  iVar2 = FUN_174e_0573(10);
  if (iVar2 < 4) {
    uVar6 = 0x803e;
  }
  else {
    iVar2 = FUN_174e_0573(10);
    if (iVar2 < 6) {
      uVar6 = 0x803d;
    }
    else {
      uVar6 = 0x803f;
    }
  }
  iVar2 = DAT_5057_0120 / 4;
  bVar1 = *(byte *)((uVar6 & 0x7fff) * 0x21 + 3);
  iVar5 = DAT_5057_0120 % 4;
  uVar3 = FUN_31b3_00f9(uVar6,0,DAT_5057_0120 / 4 + 1,0,0);
  do {
    iVar4 = FUN_174e_0573(0x18);
    iVar7 = iVar4 + DAT_5057_0114 + -1;
    iVar4 = FUN_174e_0573(0x10);
    iVar4 = iVar4 + DAT_5057_0116 + -1;
  } while (*(int *)((int)DAT_5057_0108 + iVar7 * 400 + iVar4 * 8 + 6) != 2);
  FUN_2de8_2e6e(uVar3,iVar5,(iVar2 + 1) / (int)(uint)bVar1,iVar7,iVar4);
  FUN_437f_0767(uVar3,iVar5);
  return 0;
}

