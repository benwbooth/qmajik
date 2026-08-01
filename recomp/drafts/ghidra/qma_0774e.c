/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_026e at 174e:026e
 * Census entries: 0F5E:026E
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_174e_026e(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  
  uVar3 = 0x4fe3;
  iVar2 = DAT_6194_09ab;
  if ((DAT_5057_000e <= param_1) && (DAT_6194_09ab == 0x35)) {
    iVar2 = 0x3e;
  }
  for (iVar1 = 0; param_1 * 2 + iVar1 < iVar2; iVar1 = iVar1 + 1) {
    FUN_1000_16bc(DAT_6194_098b * param_1 + DAT_6194_0993 + DAT_6194_0993 * iVar1,
                  (DAT_6194_09a9 / 2 + 5) * param_2,DAT_5057_0100,_DAT_5057_0102,0,uVar3);
  }
  return 0;
}

