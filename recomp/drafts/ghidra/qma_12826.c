/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_0076 at 227b:0076
 * Census entries: 1A8B:0076
 */


undefined2 __cdecl16far FUN_227b_0076(void)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = 0x4fe3;
  for (iVar1 = 0; iVar1 < DAT_5a14_0ec4; iVar1 = iVar1 + 1) {
    *(undefined2 *)(iVar1 * 0x40 + 0xf0) = 0;
    *(undefined2 *)(iVar1 * 0x40 + 0xee) = 0;
    FUN_2bbc_1498(iVar1 * 0x40 + 0xb2,(char *)s_Opal_gem_50ae_4d61 + 3,0x13d9,
                  (char *)s_Opal_gem_50ae_4d61 + 3,uVar2);
  }
  DAT_5a14_0ec2 = 0;
  DAT_5a14_0ec4 = 0;
  return 0;
}

