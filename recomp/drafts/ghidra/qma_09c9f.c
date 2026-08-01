/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_27bf at 174e:27bf
 * Census entries: 0F5E:27BF
 */


undefined2 __cdecl16far FUN_174e_27bf(void)

{
  int iVar1;
  char *pcVar2;
  undefined2 *puVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  int local_e;
  int local_c;
  int local_a;
  int local_8;
  uint local_6;
  char *pcStack_4;
  
  uVar7 = 0x4fe3;
  for (local_a = 0; local_a < DAT_5057_0120 / 0x14 + 1; local_a = local_a + 1) {
    local_e = 0;
    local_c = 0;
    while (*(int *)((int)DAT_5057_0108 + local_e * 400 + local_c * 8 + 6) != 6) {
      local_e = FUN_174e_0573(0x60,uVar7);
      local_e = local_e + 2;
      local_c = FUN_174e_0573(0x2e);
      local_c = local_c + 2;
    }
    for (local_8 = 0; iVar4 = (DAT_5057_0120 / 0x14 + 1) * 3,
        iVar4 - local_8 != 0 && local_8 <= iVar4; local_8 = local_8 + 1) {
      iVar4 = 0;
      iVar5 = 0;
      while ((*(int *)((int)DAT_5057_0108 + iVar4 * 400 + iVar5 * 8 + 6) != 6 ||
             (iVar1 = FUN_174e_2374(iVar4,iVar5), iVar1 == 0))) {
        iVar4 = FUN_174e_0573((DAT_5057_0120 / 0x14 + 1) * 2);
        iVar4 = (DAT_5057_0120 / 0x14 + local_e + 1) - iVar4;
        iVar5 = FUN_174e_0573((DAT_5057_0120 / 0x14 + 1) * 2);
        iVar5 = (DAT_5057_0120 / 0x14 + local_c + 1) - iVar5;
      }
      pcStack_4 = (char *)s_long_knife_50ae_43f6 + 6;
      uVar6 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
      puVar3 = (undefined2 *)
               ((int)DAT_50ac_0012 + *(int *)((int)DAT_5057_0108 + iVar4 * 400 + iVar5 * 8 + 4) * 4)
      ;
      local_6 = FUN_141d_2648(*puVar3,puVar3[1],0x25);
      pcVar2 = (char *)((uint)pcStack_4 | local_6);
      if (pcVar2 == (char *)0x0) {
        local_6 = FUN_31b3_00f9(0x25,0,0,0,0);
        FUN_1af5_019e(iVar4,iVar5,local_6,pcVar2);
        pcStack_4 = pcVar2;
      }
      *(int *)(local_6 + 0x12) = *(int *)(local_6 + 0x12) + (DAT_5057_0120 / 10) * -0x78;
    }
  }
  return 0;
}

