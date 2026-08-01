/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_00cb at 227b:00cb
 * Census entries: 1A8B:00CB
 */


undefined2 __cdecl16far FUN_227b_00cb(undefined2 param_1,undefined2 param_2,int param_3,int param_4)

{
  int iVar1;
  
  if (DAT_5a14_0ec4 < 0x34) {
    iVar1 = DAT_5a14_0ec4 * 0x40;
    *(undefined2 *)(iVar1 + 0xf0) = param_2;
    *(undefined2 *)(iVar1 + 0xee) = param_1;
    iVar1 = DAT_5a14_0ec2 * 4;
    DAT_5a14_0ec2 = DAT_5a14_0ec2 + 1;
    FUN_2bbc_1498(DAT_5a14_0ec4 * 0x40 + 0xb2,(char *)s_Opal_gem_50ae_4d61 + 3,
                  *(undefined2 *)(iVar1 + 0xdf2),*(undefined2 *)(iVar1 + 0xdf4),0x4fe3);
    FUN_2bbc_14ca(DAT_5a14_0ec4 * 0x40 + 0xb2,(char *)s_Opal_gem_50ae_4d61 + 3,0x13db,
                  (char *)s_Opal_gem_50ae_4d61 + 3);
    if (param_3 != 0 || param_4 != 0) {
      FUN_2bbc_14ca(DAT_5a14_0ec4 * 0x40 + 0xb2,(char *)s_Opal_gem_50ae_4d61 + 3,param_3,param_4);
      FUN_2bbc_14ca(DAT_5a14_0ec4 * 0x40 + 0xb2,(char *)s_Opal_gem_50ae_4d61 + 3,0x13db,
                    (char *)s_Opal_gem_50ae_4d61 + 3);
    }
    DAT_5a14_0ec4 = DAT_5a14_0ec4 + 1;
  }
  return 0;
}

