/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_14cc at 31b3:14cc
 * Census entries: 29C3:14CC
 */


undefined2 __cdecl16far FUN_31b3_14cc(undefined4 param_1,undefined2 param_2,undefined2 param_3)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  iVar1 = (int)param_1;
  if (((((*(char *)(iVar1 + 0x27) == '\x03') || (*(char *)(iVar1 + 0x27) == '\x05')) ||
       (*(char *)(iVar1 + 0x27) == '\x06')) || (*(char *)(iVar1 + 0x27) == '\t')) &&
     (*(byte *)(iVar1 + 0x28) <= *(byte *)((int)DAT_5057_0135 + 0x28))) {
    if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x351,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    FUN_31b3_1399(iVar1,uVar2,param_2,param_3,0x4fe3);
  }
  else if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x340,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  return 0;
}

