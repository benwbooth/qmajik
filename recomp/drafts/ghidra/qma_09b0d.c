/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_262d at 174e:262d
 * Census entries: 0F5E:262D
 */


undefined2 __cdecl16far FUN_174e_262d(void)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  char *pcVar5;
  char *pcVar6;
  char *pcVar7;
  uint uVar8;
  undefined2 uVar9;
  int local_4;
  
  uVar9 = 0x4fe3;
  for (local_4 = 0; local_4 < 0x19; local_4 = local_4 + 1) {
    do {
      iVar1 = FUN_174e_0573(0x62,uVar9);
      iVar1 = iVar1 + 1;
      iVar2 = FUN_174e_0573(0x30);
      uVar8 = iVar2 + 1;
      pcVar5 = (char *)s_broad_sword_50ae_43a2 + 5;
    } while (*(int *)((int)DAT_5057_0108 + iVar1 * 400 + uVar8 * 8 + 6) != 2);
    uVar3 = FUN_174e_0573(10,0x45e,0x11);
    iVar2 = FUN_31b3_00f9(0x429,0,uVar3);
    *(uint *)(iVar2 + 0xc) = *(uint *)(iVar2 + 0xc) | 1;
    pcVar6 = pcVar5;
    iVar4 = FUN_31b3_00f9(0x47,0,iVar1 * 0x100 | uVar8,0,0);
    pcVar7 = pcVar6;
    FUN_31b3_01cb(iVar2,pcVar5,iVar4,pcVar6);
    *(uint *)(iVar4 + 0xc) = *(uint *)(iVar4 + 0xc) | 1;
    uVar3 = FUN_31b3_00f9(0x48,0,0xa7,0x413,0);
    FUN_31b3_01cb(iVar4,pcVar6,uVar3,pcVar7);
    FUN_1af5_019e(iVar1,uVar8,iVar2,pcVar5);
    if ((0x14 < DAT_5057_0120) && (iVar2 = FUN_174e_0573(0x14), iVar2 < 10)) {
      FUN_1f48_2bbc(iVar1,uVar8);
    }
  }
  return 0;
}

