/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_2943 at 3bd6:2943
 * Census entries: 33E6:2943
 */


undefined2 __cdecl16far FUN_3bd6_2943(undefined2 param_1,undefined2 param_2,int param_3,int param_4)

{
  byte *pbVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  
  if (*(char *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2) == ' ') {
    iVar4 = *(int *)((int)DAT_5057_0108 + param_3 * 400 + param_4 * 8 + 6);
    uVar2 = FUN_1d01_0eef(param_3,param_4,0x4fe3);
    if (((iVar4 != 3) && (uVar2 != 0xdb)) || (iVar3 = FUN_3bd6_28ec(param_3,param_4), iVar3 == 0)) {
      uVar5 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
      if (((uVar2 & 0xff) == 0xdb) && ((int)uVar2 >> 8 == DAT_6194_099b)) {
        *(undefined1 *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2) = (char)uVar2;
      }
      else {
        *(undefined1 *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2) =
             *(undefined1 *)(iVar4 * 0xb + 0x40cc);
      }
      iVar4 = FUN_141d_1a33(param_3,param_4);
      if (iVar4 == 0) {
        pbVar1 = (byte *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2 + 1);
        *pbVar1 = *pbVar1 | 1;
      }
      else {
        FUN_1000_11c6(((param_3 - DAT_5057_0114) + 1) * DAT_6194_098b,
                      ((param_4 - DAT_5057_0116) + 1) * DAT_6194_09a3);
        DAT_5057_0060 = *(undefined1 *)((int)DAT_5057_013b + param_3 * 100 + param_4 * 2);
        FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
      }
    }
  }
  return 0;
}

