/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_1905 at 174e:1905
 * Census entries: 0F5E:1905
 */


undefined2 __cdecl16far FUN_174e_1905(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  int iVar6;
  undefined2 uVar7;
  int local_e;
  undefined2 local_c;
  int local_4;
  
  uVar7 = 0x4fe3;
  iVar1 = FUN_174e_0573(0x14,0x4fe3);
  iVar2 = FUN_174e_0573(0x14,uVar7);
  local_c = 0;
  iVar3 = FUN_174e_0573(5,uVar7);
  iVar3 = iVar3 + 4;
  uVar5 = -iVar3;
  do {
    if (iVar3 <= (int)uVar5) {
      return local_c;
    }
    for (iVar6 = -iVar3; iVar6 < iVar3; iVar6 = iVar6 + 1) {
      if ((((iVar6 < 2) && (-2 < iVar6)) && ((int)uVar5 < 2)) && (-2 < (int)uVar5)) {
        uVar7 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
        if (*(int *)((int)DAT_5057_0108 + (uVar5 + param_1) * 400 + (iVar6 + param_2) * 8 + 6) == 2)
        {
          local_c = 1;
        }
        if (*(int *)((int)DAT_5057_0108 + (uVar5 + param_1) * 400 + (iVar6 + param_2) * 8 + 6) != 2)
        {
          FUN_1af5_0a63(uVar5 + param_1,iVar6 + param_2,DAT_5057_0120);
        }
      }
      iVar4 = FUN_174e_2374(uVar5 + param_1,iVar6 + param_2);
      if (iVar4 != 0) {
        if (iVar1 < 0xb) {
          iVar4 = iVar6;
          if (iVar6 < 0) {
            iVar4 = -iVar6;
          }
          if ((uVar5 ^ (int)uVar5 >> 0xf) - ((int)uVar5 >> 0xf) == iVar4) {
LAB_174e_1a46:
            uVar7 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
            if (*(int *)((int)DAT_5057_0108 + (uVar5 + param_1) * 400 + (iVar6 + param_2) * 8 + 6)
                == 2) {
              local_c = 1;
            }
            if (*(int *)((int)DAT_5057_0108 + (uVar5 + param_1) * 400 + (iVar6 + param_2) * 8 + 6)
                != 2) {
              FUN_1af5_0a63(uVar5 + param_1,iVar6 + param_2,DAT_5057_0120);
            }
          }
        }
        else if ((uVar5 == 0) || (iVar6 == 0)) goto LAB_174e_1a46;
        if (10 < iVar2) {
          for (local_e = 0; local_e < 2; local_e = local_e + 1) {
            do {
              local_4 = FUN_174e_0573(9);
            } while (local_4 == 5);
            while (iVar4 = FUN_174e_2374(*(int *)(local_4 * 2 + 0x24) + param_1 + uVar5,
                                         *(int *)(local_4 * 2 + 0x10) + param_2 + iVar6), iVar4 == 0
                  ) {
              do {
                local_4 = FUN_174e_0573(9);
              } while (local_4 == 5);
            }
            FUN_1af5_0a63(*(int *)(local_4 * 2 + 0x24) + param_1 + uVar5,
                          *(int *)(local_4 * 2 + 0x10) + param_2 + iVar6,DAT_5057_0120);
          }
        }
      }
    }
    uVar5 = uVar5 + 1;
  } while( true );
}

