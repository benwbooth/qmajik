/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_0ebf at 1d01:0ebf
 * Census entries: 1511:0EBF
 */


undefined2 __cdecl16far FUN_1d01_0ebf(undefined4 param_1)

{
  char cVar1;
  int iVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  for (iVar2 = 0; uVar3 = (undefined2)((ulong)param_1 >> 0x10),
      *(char *)((int)param_1 + iVar2) != '\0'; iVar2 = iVar2 + 1) {
    cVar1 = FUN_174e_0573(0x3a,uVar4);
    *(char *)((int)param_1 + iVar2) = cVar1 + '@';
  }
  return 0;
}

