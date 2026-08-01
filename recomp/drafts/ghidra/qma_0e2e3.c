/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_12d3 at 1d01:12d3
 * Census entries: 1511:12D3
 */


int __cdecl16far FUN_1d01_12d3(undefined4 param_1,int param_2)

{
  int iVar1;
  undefined2 uVar2;
  int *local_a;
  
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  iVar1 = (int)param_1;
  if ((*(int *)(iVar1 + 0x19) == 0 && *(int *)(iVar1 + 0x1b) == 0) ||
     (local_a = (int *)*(undefined4 *)(iVar1 + 0x19), *local_a == 0)) {
    iVar1 = 0;
  }
  else {
    iVar1 = 0;
    while ((*local_a != 0 && (*(int *)(*local_a * 10 + 0x67c) <= param_2))) {
      iVar1 = iVar1 + 1;
      while( true ) {
        if (*local_a == 0) break;
        local_a = (int *)CONCAT22(local_a._2_2_,(int *)local_a + 1);
      }
      local_a = (int *)CONCAT22(local_a._2_2_,(int *)local_a + 1);
    }
  }
  return iVar1;
}

