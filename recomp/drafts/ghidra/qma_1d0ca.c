/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_150a at 2bbc:150a
 * Census entries: 23CC:150A
 */


int __cdecl16far FUN_2bbc_150a(char *param_1)

{
  int iVar1;
  
  iVar1 = 0;
  while (*param_1 != '\0') {
    iVar1 = iVar1 + 1;
    param_1 = (char *)CONCAT22(param_1._2_2_,(char *)param_1 + 1);
  }
  return iVar1;
}

