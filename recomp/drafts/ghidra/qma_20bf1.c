/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_2d71 at 2de8:2d71
 * Census entries: 25F8:2D71
 */


undefined2 __cdecl16far FUN_2de8_2d71(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined2 uVar7;
  
  uVar7 = (undefined2)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  iVar1 = FUN_2de8_2d17((char *)s_you_must_have_two_potions__5f81_0601 + 0x13 +
                        *(byte *)(iVar5 + 0x2b),0x4fe3);
  iVar2 = FUN_2de8_2d17(*(byte *)(iVar5 + 0x2b) + 0xc);
  iVar3 = FUN_2de8_2d44((char *)s_you_must_have_two_potions__5f81_0601 + 0x13 +
                        *(byte *)(iVar5 + 0x2c));
  iVar4 = FUN_2de8_2d44(*(byte *)(iVar5 + 0x2c) + 0xc);
  for (iVar6 = iVar1; iVar6 <= iVar2; iVar6 = iVar6 + 1) {
    FUN_2de8_24d7(*(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c),iVar6,iVar3);
    FUN_2de8_24d7(*(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c),iVar6,iVar4);
  }
  for (; iVar3 <= iVar4; iVar3 = iVar3 + 1) {
    FUN_2de8_24d7(*(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c),iVar1,iVar3);
    FUN_2de8_24d7(*(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c),iVar2,iVar3);
  }
  return 0;
}

