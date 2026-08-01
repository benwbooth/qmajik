/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_0583 at 354c:0583
 * Census entries: 2D5C:0583
 */


undefined2 __cdecl16far FUN_354c_0583(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  uint uVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  
  uVar3 = (undefined2)((ulong)param_2 >> 0x10);
  uVar2 = *(uint *)((int)param_2 + 8) & 0x7fff;
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar1 = (int)param_1;
  if (((uint)*(byte *)(iVar1 + 0x27) == *(uint *)(uVar2 * 0x21 + 0x17)) &&
     (((-1 < *(int *)(uVar2 * 0x21 + 0x19) &&
       ((uint)*(byte *)(iVar1 + 0x26) == *(uint *)(uVar2 * 0x21 + 0x19))) ||
      (*(int *)(uVar2 * 0x21 + 0x19) < 0)))) {
    *(byte *)(iVar1 + 0x30) = *(byte *)(iVar1 + 0x30) & 0xfd;
    FUN_354c_0366(0x354c,iVar1,uVar4,(int)param_2,uVar3,0x4fe3);
  }
  return 1;
}

