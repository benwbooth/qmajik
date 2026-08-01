/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4874_0851 at 4874:0851
 * Census entries: 4084:0851
 */


void FUN_4874_0851(void)

{
  undefined4 uVar1;
  int iVar2;
  
  uVar1 = *(undefined4 *)((int)DAT_5057_0135 + 0x14);
  if (*(byte *)((int)uVar1 + 9) < 0xe) {
    iVar2 = FUN_174e_0573(0x14,0x4fe3);
    if (iVar2 < 10) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x1d4,0x626a);
    }
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x1e9,0x626a);
}

