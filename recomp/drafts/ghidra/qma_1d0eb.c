/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_152b at 2bbc:152b
 * Census entries: 23CC:152B
 */


undefined2 __cdecl16far FUN_2bbc_152b(char *param_1,char *param_2)

{
  undefined2 uVar1;
  
  while (*param_1 != '\0') {
    if (*param_1 != *param_2) goto LAB_2bbc_1560;
    param_2 = (char *)CONCAT22(param_2._2_2_,(char *)param_2 + 1);
    param_1 = (char *)CONCAT22(param_1._2_2_,(char *)param_1 + 1);
  }
  if (*param_2 == '\0') {
    uVar1 = 0;
  }
  else {
LAB_2bbc_1560:
    uVar1 = 1;
  }
  return uVar1;
}

