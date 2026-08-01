/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_1c66 at 4625:1c66
 * Census entries: 3E35:1C66
 */


undefined2 __cdecl16far FUN_4625_1c66(int param_1,uint param_2,uint param_3)

{
  uint uVar1;
  uint uVar2;
  undefined2 uVar3;
  
  uVar3 = 0x4fe3;
  for (uVar2 = 0; uVar2 < param_3 / DAT_6194_001c; uVar2 = uVar2 + 1) {
    uVar1 = FUN_4eff_001e(uVar3);
    FUN_4f46_0005((uVar1 % param_2 + param_1) - (param_2 >> 1));
  }
  FUN_4f46_0038();
  return 0;
}

