/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2721_0898 at 2721:0898
 * Census entries: 1758:8628
 */


int __cdecl16far FUN_2721_0898(undefined4 param_1)

{
  int iVar1;
  
  if (((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) ||
     (*(int *)((int)param_1 + 0x10) == 0 && *(int *)((int)param_1 + 0x12) == 0)) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x1d1,(char *)s_sparkling_fountain_50ae_4ee9 + 8,0x4fe3);
    }
    do {
      iVar1 = FUN_174e_0573(9);
    } while (iVar1 == 5);
  }
  else {
    iVar1 = FUN_141d_097d((uint)*(byte *)((int)param_1 + 0x2b) -
                          (uint)*(byte *)((int)*(undefined4 *)((int)param_1 + 0x10) + 0x2b),
                          (uint)*(byte *)((int)param_1 + 0x2b) -
                          (uint)*(byte *)((int)*(undefined4 *)((int)param_1 + 0x10) + 0x2b));
  }
  return iVar1;
}

