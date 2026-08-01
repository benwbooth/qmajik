/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_3663 at 31b3:3663
 * Census entries: 29C3:3663
 */


undefined2 __cdecl16far FUN_31b3_3663(undefined4 param_1)

{
  byte *pbVar1;
  byte bVar2;
  byte bVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  undefined2 uVar8;
  
  uVar8 = (undefined2)((ulong)param_1 >> 0x10);
  iVar5 = (int)param_1;
  bVar2 = *(byte *)(iVar5 + 0xd);
  bVar3 = *(byte *)(iVar5 + 0xe);
  FUN_4625_1249(0xd,0x4fe3);
  FUN_1af5_0cd1(iVar5,uVar8);
  pbVar1 = (byte *)((int)DAT_5057_013b + (uint)bVar2 * 100 + (uint)bVar3 * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  iVar7 = -1;
  iVar6 = -1;
  do {
    iVar4 = FUN_4eb8_0006(iVar6 - (uint)bVar2);
    if (9 < iVar4) {
      iVar4 = FUN_4eb8_0006(iVar7 - (uint)bVar3);
      if (9 < iVar4) {
        iVar4 = FUN_174e_2374(iVar6,iVar7);
        if (iVar4 != 0) {
          iVar4 = FUN_1af5_1b6a(iVar6,iVar7);
          if (iVar4 != 0) {
            FUN_1af5_1e4d(iVar6,iVar7,iVar5,uVar8);
            return 0;
          }
        }
      }
    }
    iVar6 = FUN_174e_0573(0x62);
    iVar6 = iVar6 + 1;
    iVar7 = FUN_174e_0573(0x30);
    iVar7 = iVar7 + 1;
  } while( true );
}

