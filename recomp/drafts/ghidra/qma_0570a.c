/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_153a at 141d:153a
 * Census entries: 0C2D:153A
 */


undefined2 __cdecl16far FUN_141d_153a(int param_1,int param_2,int param_3,int param_4)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  int iVar5;
  
  uVar1 = *(undefined4 *)
           ((int)DAT_50ac_000e + *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 2) * 4)
  ;
  iVar5 = (int)uVar1;
  uVar4 = (undefined2)((ulong)uVar1 >> 0x10);
  iVar2 = FUN_141d_19e1(iVar5,uVar4,0x4fe3);
  if (iVar2 == 0) {
    DAT_5057_0114 = (char *)s_you_must_have_two_potions__5f81_0601 + 0x13 + *(byte *)(iVar5 + 0x2b);
    DAT_5057_0116 = *(byte *)(iVar5 + 0x2c) - 8;
    DAT_5057_0116 = FUN_141d_14e0(DAT_5057_0116);
    DAT_5057_0114 = (char *)FUN_141d_150d(DAT_5057_0114);
LAB_141d_1732:
    FUN_141d_1816(DAT_5057_0114,DAT_5057_0116,0);
    uVar4 = 1;
  }
  else {
    iVar2 = DAT_5057_0116 + param_4;
    iVar5 = (int)DAT_5057_0114 + DAT_5057_000e;
    iVar3 = (int)DAT_5057_0114 + param_4;
    if (((DAT_5057_0116 + DAT_5057_000c) - param_4 <= param_2) &&
       (((param_3 == 0x150 || (param_3 == 0x14f)) || (param_3 == 0x151)))) {
      DAT_5057_0116 = DAT_5057_0116 + DAT_5057_000c + param_4 * -3;
      if (0x32 - DAT_5057_000c / 2 < DAT_5057_0116) {
        DAT_5057_0116 = 0x32 - DAT_5057_000c / 2;
      }
      if (DAT_5057_012b != DAT_5057_0116) goto LAB_141d_1732;
    }
    if ((param_2 <= iVar2) && (((param_3 == 0x148 || (param_3 == 0x147)) || (param_3 == 0x149)))) {
      DAT_5057_0116 = param_4 * 3 + (DAT_5057_0116 - DAT_5057_000c);
      DAT_5057_0116 = FUN_141d_14e0(DAT_5057_0116);
      if (DAT_5057_012b != DAT_5057_0116) goto LAB_141d_1732;
    }
    if ((iVar5 - param_4 <= param_1) &&
       (((param_3 == 0x149 || (param_3 == 0x14d)) || (param_3 == 0x151)))) {
      DAT_5057_0114 = (char *)((int)DAT_5057_0114 + DAT_5057_000e + param_4 * -3);
      if (100 - DAT_5057_000e / 2 < (int)DAT_5057_0114) {
        DAT_5057_0114 = (char *)(100 - DAT_5057_000e / 2);
      }
      if ((char *)DAT_5057_0129 != DAT_5057_0114) goto LAB_141d_1732;
    }
    if ((param_1 <= iVar3) && (((param_3 == 0x14b || (param_3 == 0x147)) || (param_3 == 0x14f)))) {
      DAT_5057_0114 = (char *)(param_4 * 3 + ((int)DAT_5057_0114 - DAT_5057_000e));
      DAT_5057_0114 = (char *)FUN_141d_150d(DAT_5057_0114);
      if ((char *)DAT_5057_0129 != DAT_5057_0114) goto LAB_141d_1732;
    }
    uVar4 = 0;
  }
  return uVar4;
}

