/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2bbc_1870 at 2bbc:1870
 * Census entries: 23CC:1870
 */


undefined2 __cdecl16far FUN_2bbc_1870(undefined4 param_1,undefined2 param_2,undefined2 param_3)

{
  bool bVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  uint uVar7;
  int iVar8;
  undefined2 uVar9;
  
  uVar9 = (undefined2)((ulong)param_1 >> 0x10);
  iVar8 = (int)param_1;
  uVar2 = (uint)*(byte *)((int)*(undefined4 *)(iVar8 + 0x10) + 0x2b) - (uint)*(byte *)(iVar8 + 0x2b)
  ;
  uVar3 = (uint)*(byte *)((int)*(undefined4 *)(iVar8 + 0x10) + 0x2c) - (uint)*(byte *)(iVar8 + 0x2c)
  ;
  uVar7 = (int)uVar2 >> 0xf;
  if (((int)((uVar2 ^ uVar7) - uVar7) < 2) &&
     (uVar7 = (int)uVar3 >> 0xf, (int)((uVar3 ^ uVar7) - uVar7) < 2)) {
    FUN_141d_2a22(iVar8,uVar9,param_2,param_3);
    *(int *)(iVar8 + 0x24) = *(int *)(iVar8 + 0x24) + 1;
  }
  else {
    iVar4 = FUN_174e_0573(100,0x4fe3);
    if (iVar4 < 0x22) {
      FUN_141d_2a22(iVar8,uVar9,param_2,param_3);
    }
    iVar4 = FUN_141d_097d(uVar2,uVar3);
    iVar5 = FUN_227b_0c00(iVar8,uVar9,iVar4);
    if (iVar5 == 0) {
      iVar5 = FUN_174e_0573(100);
      bVar1 = iVar5 < 0x33;
      if (bVar1) {
        iVar5 = FUN_227b_0c00(iVar8,uVar9,*(undefined2 *)(iVar4 * 4 + 0x3a));
      }
      else {
        iVar5 = FUN_227b_0c00(iVar8,uVar9,*(undefined2 *)(iVar4 * 4 + 0x38));
      }
      if (iVar5 == 0) {
        if (bVar1) {
          iVar5 = FUN_227b_0c00(iVar8,uVar9,*(undefined2 *)(iVar4 * 4 + 0x38));
        }
        else {
          iVar5 = FUN_227b_0c00(iVar8,uVar9,*(undefined2 *)(iVar4 * 4 + 0x3a));
        }
        if (iVar5 == 0) {
          if (bVar1) {
            iVar5 = FUN_227b_0c00(iVar8,uVar9,*(undefined2 *)(*(int *)(iVar4 * 4 + 0x3a) * 4 + 0x3a)
                                 );
          }
          else {
            iVar5 = FUN_227b_0c00(iVar8,uVar9,*(undefined2 *)(*(int *)(iVar4 * 4 + 0x38) * 4 + 0x38)
                                 );
          }
          if (iVar5 == 0) {
            if (bVar1) {
              iVar4 = FUN_227b_0c00(iVar8,uVar9,
                                    *(undefined2 *)(*(int *)(iVar4 * 4 + 0x38) * 4 + 0x38));
            }
            else {
              iVar4 = FUN_227b_0c00(iVar8,uVar9,
                                    *(undefined2 *)(*(int *)(iVar4 * 4 + 0x3a) * 4 + 0x3a));
            }
            if (iVar4 == 0) {
              uVar6 = FUN_174e_0573(9,0x414,0xa5);
              uVar6 = FUN_141d_2521(iVar8,uVar9,0x1a,0,uVar6);
              FUN_2bbc_16e3(iVar8,uVar9,uVar6,uVar7);
            }
          }
        }
      }
    }
  }
  return 1;
}

