/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_0651 at 1f48:0651
 * Census entries: 1758:0651
 */


int __cdecl16far FUN_1f48_0651(undefined4 param_1,int param_2)

{
  int iVar1;
  int *local_6;
  
  iVar1 = 0;
  local_6 = (int *)*(undefined4 *)((int)param_1 + 4);
  if ((int *)local_6 == (int *)0x0 && (int)((ulong)local_6 >> 0x10) == 0) {
    iVar1 = 0;
  }
  else {
    while ((*local_6 != 0 && ((int)(uint)*(byte *)(*local_6 * 5 + 4) <= param_2))) {
      local_6 = (int *)CONCAT22(local_6._2_2_,(int *)local_6 + 1);
      iVar1 = iVar1 + 1;
    }
  }
  return iVar1;
}

