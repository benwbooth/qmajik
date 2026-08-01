/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_2cb3 at 3f51:2cb3
 * Census entries: 3761:2CB3
 */


undefined2 __cdecl16far FUN_3f51_2cb3(undefined4 param_1,undefined4 param_2)

{
  char *pcVar1;
  undefined1 uVar2;
  int iVar3;
  int iVar4;
  
  iVar4 = (int)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  pcVar1 = (char *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x13);
  *pcVar1 = *pcVar1 + (char)((int)((uint)*(byte *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x12) *
                                  *(int *)((int)param_2 + 0x12)) / 0x1e);
  if (*(byte *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x12) <
      *(byte *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x13)) {
    uVar2 = *(undefined1 *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x12);
  }
  else {
    uVar2 = *(undefined1 *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x13);
  }
  *(undefined1 *)((int)*(undefined4 *)(iVar3 + 0x14) + 0x13) = uVar2;
  if ((DAT_5057_0145 == iVar4) && (DAT_5057_0143 == iVar3)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x432,0x60d9,0x4fe3);
  }
  return 0;
}

