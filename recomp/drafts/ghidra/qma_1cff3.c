/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_1433 at 2bbc:1433
 * Census entries: 23CC:1433
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __cdecl16far FUN_2bbc_1433(uint param_1)

{
  int iVar1;
  int iVar2;
  
  if ((param_1 & 1) != 0) {
    param_1 = param_1 + 1;
  }
  if (DAT_5c59_0004 < param_1) {
    iVar2 = 0;
    iVar1 = FUN_4c39_022d(0x1000,0,0x4fe3);
    _DAT_5c59_0000 = CONCAT22(iVar2,iVar1);
    if (iVar1 == 0 && iVar2 == 0) {
      FUN_174e_061e(0x4c39,0x303,(char *)s_yellow_fungus_50ae_4fa2 + 7);
    }
    DAT_5c59_0004 = 0x1000;
  }
  iVar1 = (int)_DAT_5c59_0000;
  _DAT_5c59_0000 = CONCAT22(_DAT_5c59_0002,iVar1 + param_1);
  DAT_5c59_0004 = DAT_5c59_0004 - param_1;
  return iVar1;
}

