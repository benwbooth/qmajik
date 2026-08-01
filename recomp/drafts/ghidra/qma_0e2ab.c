/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_129b at 1d01:129b
 * Census entries: 1511:129B
 */


int __cdecl16far FUN_1d01_129b(int param_1)

{
  int iVar1;
  char *local_6;
  
  iVar1 = 0;
  local_6 = (char *)*(undefined4 *)(param_1 * 4 + 0x4187);
  while (*local_6 != '\0') {
    iVar1 = iVar1 + 1;
    local_6 = (char *)CONCAT22(local_6._2_2_,(char *)local_6 + 0xb);
  }
  return iVar1;
}

