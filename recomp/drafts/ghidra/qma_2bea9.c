/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_0149 at 3bd6:0149
 * Census entries: 33E6:0149
 */


undefined2 __cdecl16far FUN_3bd6_0149(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  char local_6;
  
  uVar6 = 0x4fe3;
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  if (*(int *)(iVar2 + 0x10) != 0x80) {
    uVar5 = (undefined2)((ulong)param_2 >> 0x10);
    iVar3 = (int)param_2;
    if (*(int *)(iVar3 + 0xc) != 0x80) {
      local_6 = (char)(*(int *)(iVar3 + 0x12) / 3) + '\x01';
      iVar1 = FUN_174e_0573(10,0x4fe3);
      if ((iVar1 < 4) &&
         (iVar1 = FUN_141d_1a33(*(undefined1 *)(iVar2 + 0xd),*(undefined1 *)(iVar2 + 0xe)),
         iVar1 != 0)) {
        FUN_4625_1249(0xc);
        iVar1 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)(iVar2 + 0xd),
                              *(undefined1 *)(iVar2 + 0xe));
        if (iVar1 != 0) {
          FUN_1000_16bc((((uint)*(byte *)(iVar2 + 0xd) - DAT_5057_0114) + 1) * DAT_6194_098b,
                        (((uint)*(byte *)(iVar2 + 0xe) - DAT_5057_0116) + 1) * DAT_6194_09a3,
                        DAT_5057_0110,DAT_5057_0112,0);
          FUN_1000_11c6((((uint)*(byte *)(iVar2 + 0xd) - DAT_5057_0114) + 1) * DAT_6194_098b,
                        (((uint)*(byte *)(iVar2 + 0xe) - DAT_5057_0116) + 1) * DAT_6194_09a3);
          DAT_5057_0060 = FUN_1d01_0eef(*(undefined1 *)(iVar2 + 0xd),*(undefined1 *)(iVar2 + 0xe));
          FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
          for (iVar1 = 0; iVar1 < 0x1389; iVar1 = iVar1 + 1) {
          }
          FUN_1000_16bc((((uint)*(byte *)(iVar2 + 0xd) - DAT_5057_0114) + 1) * DAT_6194_098b,
                        (((uint)*(byte *)(iVar2 + 0xe) - DAT_5057_0116) + 1) * DAT_6194_09a3,
                        DAT_5057_0110,DAT_5057_0112,0);
          FUN_1000_11c6((((uint)*(byte *)(iVar2 + 0xd) - DAT_5057_0114) + 1) * DAT_6194_098b,
                        (((uint)*(byte *)(iVar2 + 0xe) - DAT_5057_0116) + 1) * DAT_6194_09a3);
          FUN_4625_0d4c(0,0x2c,0x60a4);
          for (iVar1 = 0; iVar1 < 0x2711; iVar1 = iVar1 + 1) {
          }
        }
      }
      iVar1 = FUN_174e_0573(10,uVar6);
      if (iVar1 < 4) {
        *(char *)(iVar2 + 10) = *(char *)(iVar2 + 10) - local_6;
      }
      if (*(char *)(iVar2 + 10) != '\0') {
        return 0;
      }
      FUN_3bd6_000b(iVar2,uVar4,iVar3,uVar5);
    }
  }
  return 1;
}

