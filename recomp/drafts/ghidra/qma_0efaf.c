/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_1f9f at 1d01:1f9f
 * Census entries: 1511:1F9F
 */


int * __cdecl16far FUN_1d01_1f9f(uint param_1,int param_2)

{
  undefined4 *puVar1;
  long lVar2;
  int *piVar3;
  undefined2 uVar4;
  int *piVar5;
  int in_DX;
  int iVar6;
  int iVar7;
  int iVar8;
  undefined2 uVar9;
  undefined4 local_e;
  undefined4 local_a;
  
  uVar9 = 0x4fe3;
  piVar3 = (int *)FUN_1d01_17b6(1,0xb,0,1,0xffff,0xffff,0x4fe3);
  local_e = (int *)CONCAT22(in_DX,piVar3);
  piVar3[8] = piVar3[8] | 1;
  piVar3[8] = piVar3[8] | param_1 << 6;
  if ((param_1 & 1) == 0) {
    uVar4 = 8;
  }
  else {
    uVar4 = 7;
  }
  iVar8 = in_DX;
  uVar4 = FUN_31b3_00f9(0x94,0,uVar4,0,0);
  iVar7 = in_DX;
  FUN_1d01_1e0b(piVar3 + 10,in_DX,uVar4,iVar8,0);
  for (iVar8 = 8; 0 < iVar8; iVar8 = iVar8 + -1) {
    piVar5 = (int *)FUN_1d01_17b6(1,0xb,3,1,0xffff,0xffff,uVar9);
    local_a = (int *)CONCAT22(iVar7,piVar5);
    iVar6 = iVar7;
    uVar4 = FUN_31b3_00f9(0x94,0,iVar8 + -1,0,0);
    FUN_1d01_1e0b(piVar5 + 10,iVar7,uVar4,iVar6,0);
    iVar6 = *local_e;
    piVar5[1] = piVar3[1];
    *local_a = iVar6;
    piVar3[1] = iVar7;
    *local_e = (int)piVar5;
    if (*local_a != 0 || piVar5[1] != 0) {
      piVar5[8] = piVar5[8] | 1;
      uVar4 = (undefined2)((ulong)*(undefined4 *)local_a >> 0x10);
      iVar6 = (int)*(undefined4 *)local_a;
      *(int *)(iVar6 + 6) = iVar7;
      *(undefined2 *)(iVar6 + 4) = piVar5;
    }
  }
  puVar1 = *(undefined4 **)local_e;
  if (7 < param_2) {
    param_2 = 7;
  }
  iVar8 = 0;
  do {
    if (param_2 <= iVar8) {
      return piVar3;
    }
    local_a._0_2_ = (undefined4 *)puVar1;
    local_a._2_2_ = (undefined2)((ulong)puVar1 >> 0x10);
    if ((param_1 & 1) != 0) {
      iVar7 = 0;
      while ((uint)*(byte *)(*(int *)(iVar7 * 2 + 0x56) * 0x21 + 2) != iVar8 + 1U) {
        iVar7 = iVar7 + 1;
      }
      do {
        if ((uint)*(byte *)(*(int *)(iVar7 * 2 + 0x56) * 0x21 + 2) != iVar8 + 1U) break;
        iVar6 = FUN_174e_0573(100);
        if (0x32 < iVar6) {
          lVar2 = (ulong)*(uint *)(iVar7 * 2 + 0x56) * 0x21;
          uVar4 = (undefined2)((ulong)lVar2 >> 0x10);
          uVar9 = FUN_31b3_00f9(*(uint *)(iVar7 * 2 + 0x56) | 0x8000,
                                *(undefined2 *)((int)lVar2 + 0xb),param_2,0x464,
                                *(undefined2 *)(*(int *)(iVar7 * 2 + 0x56) * 0x21 + 0xd));
          FUN_1d01_1e0b((undefined4 *)local_a + 5,local_a._2_2_,uVar9,uVar4,0);
        }
        iVar7 = iVar7 + 1;
      } while (*(int *)(iVar7 * 2 + 0x56) != 0xff);
    }
    if ((param_1 & 2) != 0) {
      iVar7 = 0;
      while ((uint)*(byte *)(*(int *)(iVar7 * 2 + 0xb4) * 0x21 + 2) != iVar8 + 1U) {
        iVar7 = iVar7 + 1;
      }
      do {
        if ((uint)*(byte *)(*(int *)(iVar7 * 2 + 0xb4) * 0x21 + 2) != iVar8 + 1U) break;
        iVar6 = FUN_174e_0573(100);
        if (0x32 < iVar6) {
          lVar2 = (ulong)*(uint *)(iVar7 * 2 + 0xb4) * 0x21;
          uVar4 = (undefined2)((ulong)lVar2 >> 0x10);
          uVar9 = FUN_31b3_00f9(*(uint *)(iVar7 * 2 + 0xb4) | 0x8000,
                                *(undefined2 *)((int)lVar2 + 0xb),param_2,0x464,
                                *(undefined2 *)(*(int *)(iVar7 * 2 + 0xb4) * 0x21 + 0xd));
          FUN_1d01_1e0b((undefined4 *)local_a + 5,local_a._2_2_,uVar9,uVar4,0);
        }
        iVar7 = iVar7 + 1;
      } while (*(int *)(iVar7 * 2 + 0xb4) != 0xff);
    }
    puVar1 = (undefined4 *)*puVar1;
    iVar8 = iVar8 + 1;
  } while( true );
}

