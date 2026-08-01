/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_14ca at 2bbc:14ca
 * Census entries: 23CC:14CA
 */


undefined2 __cdecl16far FUN_2bbc_14ca(char *param_1,char *param_2)

{
  while (*param_1 != '\0') {
    param_1 = (char *)CONCAT22(param_1._2_2_,(char *)param_1 + 1);
  }
  while (*param_2 != '\0') {
    *param_1 = *param_2;
    param_1 = (char *)CONCAT22(param_1._2_2_,(char *)param_1 + 1);
    param_2 = (char *)CONCAT22(param_2._2_2_,(char *)param_2 + 1);
  }
  *param_1 = '\0';
  return 0;
}

