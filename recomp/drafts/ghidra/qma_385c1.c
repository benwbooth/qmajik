/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_2371 at 4625:2371
 * Census entries: 3E35:2371
 */


undefined2 __cdecl16far FUN_4625_2371(int param_1,int param_2,byte param_3)

{
  byte bVar1;
  undefined2 uVar2;
  int iVar3;
  int iVar4;
  byte bVar5;
  bool bVar6;
  int iVar7;
  byte *pbVar8;
  int iVar9;
  int iVar10;
  undefined2 uVar11;
  int local_1a;
  int local_18;
  byte local_7;
  byte *local_6;
  
  iVar7 = param_2;
  uVar11 = 0x4fe3;
  bVar1 = *(byte *)(param_3 + 0x24);
  iVar9 = 0;
  do {
    if (2 < iVar9) {
      return 0;
    }
    if (*(int *)((uint)bVar1 * 0x1e + iVar9 * 10 + 0x139) != 0) {
      uVar2 = *(undefined2 *)(iVar9 * 2 + 0x1e);
      iVar3 = *(int *)((uint)bVar1 * 0x1e + iVar9 * 10 + 0x13b);
      iVar4 = *(int *)((uint)bVar1 * 0x1e + iVar9 * 10 + 0x13d);
      local_6 = (byte *)*(undefined4 *)((uint)bVar1 * 0x1e + iVar9 * 10 + 0x13f);
      iVar10 = param_1;
      param_2 = iVar7;
      for (local_1a = 0; local_1a < iVar4; local_1a = local_1a + 1) {
        bVar6 = true;
        bVar5 = 0;
        do {
          while( true ) {
            if (!bVar6) goto LAB_4625_24cd;
            bVar5 = bVar5 + 1;
            pbVar8 = (byte *)local_6;
            if (*local_6 == 0) break;
            local_7 = 0x80;
            for (local_18 = 0; local_18 < 8; local_18 = local_18 + 1) {
              if ((*local_6 & local_7) != 0) {
                FUN_1000_21ec(iVar10,param_2,uVar2,uVar11);
              }
              iVar10 = iVar10 + 1;
              if (iVar3 + param_1 <= iVar10) {
                param_2 = param_2 + 1;
                bVar6 = false;
                iVar10 = param_1;
                if ((bool)(bVar5 & 1)) {
                  local_6 = (byte *)CONCAT22(local_6._2_2_,(byte *)local_6 + 1);
                }
                break;
              }
              local_7 = local_7 >> 1;
            }
            local_6 = (byte *)CONCAT22(local_6._2_2_,(byte *)local_6 + 1);
          }
          local_6 = (byte *)CONCAT22(local_6._2_2_,(byte *)local_6 + 1);
          iVar10 = iVar10 + 8;
        } while (iVar10 < iVar3 + param_1);
        param_2 = param_2 + 1;
        iVar10 = param_1;
        if ((bool)(bVar5 & 1)) {
          local_6 = (byte *)CONCAT22(local_6._2_2_,pbVar8 + 2);
        }
LAB_4625_24cd:
      }
      param_1 = iVar10;
      if (DAT_6194_0971 == 0) {
        return 0;
      }
    }
    iVar9 = iVar9 + 1;
  } while( true );
}

