/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_21f1 at 2de8:21f1
 * Census entries: 25F8:21F1
 */


undefined2 __cdecl16far FUN_2de8_21f1(int param_1,int param_2,undefined4 param_3)

{
  byte *pbVar1;
  char cVar2;
  int iVar3;
  undefined2 *puVar4;
  int iVar5;
  int iVar6;
  int *piVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  undefined2 local_4;
  
  uVar10 = 0x2de8;
  uVar8 = (undefined2)((ulong)param_3 >> 0x10);
  iVar6 = (int)param_3;
  cVar2 = *(char *)((*(uint *)(iVar6 + 8) & 0x7fff) * 0x21 + 4);
  if ((*(byte *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2 + 1) & 2) != 0) {
    if (cVar2 != '\0') {
      uVar10 = 0x141d;
      iVar5 = FUN_141d_1a33(param_1,param_2,0x4fe3);
      if (iVar5 != 0) {
        uVar10 = 0x141d;
        iVar5 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,param_1,param_2);
        if (iVar5 != 0) {
          FUN_1000_11c6(((param_1 - DAT_5057_0114) + 1) * DAT_6194_098b,
                        ((param_2 - DAT_5057_0116) + 1) * DAT_6194_09a3);
          uVar10 = 0x4625;
          DAT_5057_0060 = cVar2;
          FUN_4625_0d4c(DAT_6194_0999,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
          *(char *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2) = DAT_5057_0060;
          pbVar1 = (byte *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2 + 1);
          *pbVar1 = *pbVar1 | 1;
        }
      }
    }
    if (*(int *)((*(uint *)(iVar6 + 8) & 0x7fff) * 0x21 + 0x11) != 0) {
      uVar9 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
      piVar7 = (int *)((int)DAT_50ac_000e +
                      *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 2) * 4);
      iVar5 = piVar7[1];
      iVar3 = *piVar7;
      if (iVar5 != 0 || iVar3 != 0) {
        puVar4 = (undefined2 *)
                 (*(int *)((*(uint *)(iVar6 + 8) & 0x7fff) * 0x21 + 0x11) * 4 + 0x16d1);
        local_4 = (*(code *)*puVar4)(uVar10,iVar3,iVar5,iVar6,uVar8);
      }
    }
    if (*(int *)((*(uint *)(iVar6 + 8) & 0x7fff) * 0x21 + 0xf) != 0) {
      uVar9 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
      piVar7 = (int *)((int)DAT_50ac_000a +
                      *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4);
      iVar5 = piVar7[1];
      iVar3 = *piVar7;
      if (iVar5 != 0 || iVar3 != 0) {
        puVar4 = (undefined2 *)(*(int *)((*(uint *)(iVar6 + 8) & 0x7fff) * 0x21 + 0xf) * 4 + 0x16d1)
        ;
        local_4 = (*(code *)*puVar4)(uVar10,iVar3,iVar5,iVar6,uVar8);
      }
    }
    if (*(int *)((*(uint *)(iVar6 + 8) & 0x7fff) * 0x21 + 0x13) != 0) {
      puVar4 = (undefined2 *)(*(int *)((*(uint *)(iVar6 + 8) & 0x7fff) * 0x21 + 0x13) * 4 + 0x16d1);
      local_4 = (*(code *)*puVar4)(uVar10,iVar6,uVar8,param_1,param_2);
    }
    pbVar1 = (byte *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2 + 1);
    *pbVar1 = *pbVar1 & 0xfd;
  }
  return local_4;
}

