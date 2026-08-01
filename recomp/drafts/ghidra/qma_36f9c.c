/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4625_0d4c at 4625:0d4c
 * Census entries: 3E35:0D4C
 */


undefined2 __cdecl16far FUN_4625_0d4c(int param_1,char *param_2,undefined2 param_3)

{
  byte *pbVar1;
  char cVar2;
  undefined4 *puVar3;
  undefined4 uVar4;
  uint uVar5;
  int iVar6;
  char *pcVar7;
  int iVar8;
  byte in_CL;
  char *pcVar9;
  int unaff_SI;
  uint unaff_DI;
  undefined2 unaff_SS;
  bool bVar10;
  undefined4 *local_6;
  int iStack_4;
  
  if (param_1 == DAT_6194_099d) {
    FUN_1000_1f02();
    FUN_1000_175f();
  }
  else {
    cVar2 = *(char *)CONCAT22(param_3,param_2);
    _local_6 = CONCAT12(cVar2,0x4fe3);
    if ((((cVar2 == -6) || (cVar2 == -0xe)) || (cVar2 == -0xd)) ||
       ((cVar2 == -0xc || (cVar2 == -0xb)))) {
      pcVar7 = (char *)s_it_is_banished__5f81_052d + 1 + DAT_5057_000a;
      if (pcVar7 < (char *)0x4) {
        switch(pcVar7) {
        case (char *)0x0:
          pbVar1 = &stack0x065c + unaff_DI;
          *pbVar1 = *pbVar1 | in_CL;
          bVar10 = *pbVar1 == 0;
          FUN_1000_3f45();
          if (bVar10) {
            uRam00061954 = iStack_4;
            DAT_6194_0012 = 0x4fe3;
          }
          else {
            iVar6 = iStack_4;
            iVar8 = FUN_1000_3eea();
            *(undefined2 *)(iVar8 + 6) = iStack_4;
            *(undefined2 *)(iVar8 + 4) = 0x4fe3;
          }
          return 0x4feb;
        case (char *)0x1:
          *(uint *)(pcVar7 + unaff_SI + 1) = *(uint *)(pcVar7 + unaff_SI + 1) | unaff_DI;
          FUN_1000_220c();
          iVar6 = FUN_1000_168b();
          iVar6 = iVar6 >> 0xf;
          DAT_6194_096d = FUN_4c39_022d();
          DAT_6194_096f = iVar6;
          FUN_1000_0f28();
          DAT_6194_0128 = 0x11;
          DAT_6194_012c = 0x72;
          FUN_1000_17ab();
          FUN_1000_19b0();
          FUN_1000_17ec();
          FUN_1000_19b0();
          FUN_1000_17ec();
          DAT_6194_09a3 = 9;
          DAT_6194_098b = 9;
          return 0;
        case (char *)0x2:
          pcVar9 = (char *)s_long_knife_50ae_43f6 + 6;
          puVar3 = (undefined4 *)*(undefined4 *)((int)DAT_50ac_000a + (int)pcVar7 * 4);
          break;
        case (char *)0x3:
          pbVar1 = (byte *)((int)pcVar7 * 2 + 0x30);
          *pbVar1 = *pbVar1 & (byte)pcVar7;
          return 1;
        }
        do {
          local_6 = (undefined4 *)puVar3;
          iStack_4 = (int)((ulong)puVar3 >> 0x10);
          if (local_6 == (undefined4 *)0x0 && iStack_4 == 0) {
            return 1;
          }
          uVar5 = FUN_141d_2648();
          pcVar9 = (char *)((uint)pcVar9 | uVar5);
          if (pcVar9 == (char *)0x0) {
            iVar6 = FUN_141d_2648();
            if (pcVar9 != (char *)0x0 || iVar6 != 0) {
              uVar4 = *(undefined4 *)((uint)*(byte *)((int)local_6 + 0x13) * 4 + 0x4187);
              *(undefined1 *)((int)DAT_5057_013b + unaff_SI * 100 + unaff_DI * 2) =
                   *(undefined1 *)((int)uVar4 + (uint)*(byte *)((int)local_6 + 0x12) * 0xb);
              iVar6 = FUN_141d_1a33();
              if (iVar6 == 0) {
                pbVar1 = (byte *)((int)DAT_5057_013b + unaff_SI * 100 + unaff_DI * 2 + 1);
                *pbVar1 = *pbVar1 | 1;
              }
              else {
                FUN_1000_11c6();
                DAT_5057_0060 = *(undefined1 *)((int)DAT_5057_013b + unaff_SI * 100 + unaff_DI * 2);
                FUN_4625_0d4c();
              }
              return 0;
            }
            pcVar9 = (char *)0x0;
          }
          puVar3 = (undefined4 *)*puVar3;
        } while( true );
      }
      FUN_1000_1216();
      FUN_1000_120b();
      FUN_1000_16bc();
    }
    else if (cVar2 == -0x25) {
      FUN_1000_1216();
      FUN_1000_120b();
      FUN_1000_16bc();
    }
    else {
      FUN_1000_1216();
      FUN_1000_120b();
      FUN_4625_2371();
    }
  }
  return 0;
}

