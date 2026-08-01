/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2721_0764 at 2721:0764
 * Census entries: 1F31:0764
 */


undefined2 __cdecl16far FUN_2721_0764(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  
  uVar7 = 0x2721;
  uVar8 = 0x4fe3;
  uVar6 = (undefined2)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  iVar1 = *(int *)(iVar5 + 0x22);
  iVar2 = *(int *)(iVar5 + 0x20);
  if (iVar1 == 0 && iVar2 == 0) {
    uVar7 = 0x174e;
    FUN_174e_061e(0x2721,0x1c7,(char *)s_sparkling_fountain_50ae_4ee9 + 8,0x4fe3);
  }
  iVar3 = *(int *)(iVar2 + 0x10);
  iVar4 = *(int *)(iVar2 + 0xe);
  if (iVar3 == 0 && iVar4 == 0) {
    FUN_174e_061e(uVar7,0x1cc,(char *)s_sparkling_fountain_50ae_4ee9 + 8,uVar8);
  }
  if (*(int *)(iVar4 + 10) != 0) {
    FUN_2de8_2d71(DAT_5057_0143,DAT_5057_0145);
    FUN_4625_1249(8);
    iVar1 = (*(uint *)(iVar4 + 8) & 0x7fff) * 0x21;
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(*(undefined2 *)(iVar1 + 5),*(undefined2 *)(iVar1 + 7));
  }
  if ((*(byte *)(iVar5 + 0x2d) & 0x80) == 0) {
    FUN_4874_000a(DAT_5057_0143,DAT_5057_0145);
    *(int *)(iVar5 + 0x24) = *(int *)(iVar5 + 0x24) + 1;
    FUN_3f51_41f9(iVar5,uVar6,1);
    *(undefined2 *)(iVar5 + 0x22) = 0;
    *(undefined2 *)(iVar5 + 0x20) = 0;
    FUN_141d_2910(iVar2,iVar1);
  }
  return 1;
}

