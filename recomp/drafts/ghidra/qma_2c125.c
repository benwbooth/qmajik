/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_03c5 at 3bd6:03c5
 * Census entries: 33E6:03C5
 */


/* WARNING: Removing unreachable block (ram,0x0003c19b) */

undefined2 __cdecl16far FUN_3bd6_03c5(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  char local_4;
  
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  if (*(int *)(iVar2 + 0x10) != 0x80) {
    uVar5 = (undefined2)((ulong)param_2 >> 0x10);
    iVar3 = (int)param_2;
    if (*(int *)(iVar3 + 0xc) != 0x80) {
      iVar1 = *(int *)(iVar3 + 0x12) / 2;
      if (2 < iVar1) {
        *(int *)(iVar3 + 0x12) = iVar1;
        iVar3 = FUN_174e_0573(10,0x4fe3);
        if (iVar3 < 4) {
          local_4 = (char)iVar1;
          *(char *)(iVar2 + 10) = *(char *)(iVar2 + 10) - local_4;
        }
        return 0;
      }
      FUN_141d_2ce5(iVar2,uVar4,iVar3,uVar5);
    }
  }
  return 1;
}

