/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_0cc2 at 44f9:0cc2
 * Census entries: 3D09:0CC2
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_44f9_0cc2(undefined2 param_1,undefined2 param_2)

{
  undefined4 uVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  int local_a;
  int local_8;
  int *local_6;
  
  local_8 = (int)((ulong)_DAT_616d_01a8 >> 0x10);
  local_a = (int)_DAT_616d_01a8;
  iVar4 = 1;
  FUN_1af5_1f73(param_1,param_2,local_a,local_8,0x4fe3);
  while( true ) {
    FUN_44f9_1146(0x13f,(char *)s_broad_sword_50ae_43a2 + 5,local_a,local_8);
    piVar2 = (int *)DAT_5057_0131;
    uVar1 = *(undefined4 *)(iVar4 * 4 + 0x1a8);
    local_8 = (int)((ulong)uVar1 >> 0x10);
    local_a = (int)uVar1;
    iVar4 = iVar4 + 1;
    if (local_a == 0 && local_8 == 0) break;
    FUN_44f9_0639(DAT_616d_01a8,_DAT_616d_01aa,local_a,local_8);
  }
  if (DAT_616d_01a4 != (int *)0x0 || DAT_616d_01a6 != 0) {
    local_6 = _DAT_616d_01a4;
    while( true ) {
      uVar5 = (undefined2)((ulong)local_6 >> 0x10);
      piVar3 = (int *)local_6;
      if (*local_6 == 0 && piVar3[1] == 0) break;
      local_6 = *(int **)local_6;
    }
    piVar3[1] = DAT_5057_0131._2_2_;
    *local_6 = (int)piVar2;
    if ((int *)DAT_5057_0131 != (int *)0x0 || DAT_5057_0131._2_2_ != 0) {
      uVar6 = (undefined2)((ulong)*(undefined4 *)local_6 >> 0x10);
      iVar4 = (int)*(undefined4 *)local_6;
      *(undefined2 *)(iVar4 + 6) = uVar5;
      *(undefined2 *)(iVar4 + 4) = piVar3;
    }
    DAT_5057_0131._2_2_ = DAT_616d_01a6;
    DAT_5057_0131._0_2_ = DAT_616d_01a4;
    _DAT_616d_01a4 = (int *)0x0;
  }
  return 0;
}

