/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_1cb2 at 2de8:1cb2
 * Census entries: 25F8:1CB2
 */


undefined2 __cdecl16far FUN_2de8_1cb2(undefined4 param_1,undefined4 *param_2)

{
  uint uVar1;
  uint uVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  uVar1 = (uint)*(byte *)((int)param_1 + 0xd);
  uVar2 = (uint)*(byte *)((int)param_1 + 0xe);
  DAT_5ca5_19e1 = uVar1;
  DAT_5ca5_19e3 = uVar2;
  while( true ) {
    if ((undefined4 *)param_2 == (undefined4 *)0x0 && param_2._2_2_ == 0) {
      return 0;
    }
    FUN_2de8_2e6e((undefined4 *)param_2,param_2._2_2_,
                  *(int *)((int)(undefined4 *)param_2 + 0x12) /
                  (int)(uint)*(byte *)((*(uint *)((undefined4 *)param_2 + 2) & 0x7fff) * 0x21 + 3),
                  uVar1,uVar2,uVar4);
    if ((*(uint *)((undefined4 *)param_2 + 3) & 2) == 0) break;
    param_2 = (undefined4 *)*param_2;
  }
  return 0;
}

