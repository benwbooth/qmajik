/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_121d at 1d01:121d
 * Census entries: 1511:121D
 */


int __cdecl16far FUN_1d01_121d(undefined4 param_1,int param_2,int param_3)

{
  int iVar1;
  undefined2 uVar2;
  
  for (iVar1 = 0;
      (uVar2 = (undefined2)((ulong)param_1 >> 0x10),
      (int)(uint)*(byte *)((int)param_1 + 0x12) <= param_2 && (iVar1 < param_3)); iVar1 = iVar1 + 1)
  {
    param_1 = CONCAT22(uVar2,(int)param_1 + 0x21);
  }
  return iVar1;
}

