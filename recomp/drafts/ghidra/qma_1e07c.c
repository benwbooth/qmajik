/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_01fc at 2de8:01fc
 * Census entries: 25F8:01FC
 */


undefined2 __cdecl16far FUN_2de8_01fc(undefined4 param_1)

{
  undefined2 uVar1;
  undefined2 in_DX;
  undefined2 uVar2;
  undefined2 uVar3;
  
  uVar3 = 0x4fe3;
  FUN_4625_1249(0x10,0x4fe3);
  uVar1 = FUN_31b3_00f9(0x8092,0,0xf,0,0);
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  FUN_2de8_2e6e(uVar1,in_DX,0xc,*(undefined1 *)((int)param_1 + 0x2b),
                *(undefined1 *)((int)param_1 + 0x2c),uVar3,uVar1,in_DX);
  FUN_437f_0767(uVar1,in_DX);
  return 0;
}

