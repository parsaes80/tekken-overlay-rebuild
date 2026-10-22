===== 0x18001f3d0

void FUN_18001f3d0(longlong param_1,longlong param_2,undefined8 param_3,float ****param_4)

{
  longlong lVar1;
  undefined8 uVar2;
  code *pcVar3;
  char cVar4;
  ulonglong uVar5;
  longlong lVar6;
  undefined1 auStack_98 [40];
  undefined8 local_70;
  undefined8 uStack_68;
  undefined8 local_60;
  undefined8 uStack_58;
  undefined8 local_50;
  undefined8 uStack_48;
  undefined8 local_40;
  undefined7 uStack_38;
  undefined1 uStack_31;
  undefined7 uStack_30;
  undefined8 uStack_29;
  ulonglong local_20;
  
  local_20 = DAT_180166c40 ^ (ulonglong)auStack_98;
  FUN_180079770((undefined8 *)(param_1 + 0x90),param_2,param_3,param_4);
  FUN_1800c6330();
  uVar5 = FUN_1800d0760((byte *)"PostProcessing",(byte *)(param_1 + 0x40));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfffffffe | (uint)*(byte *)(param_1 + 0x40);
  }
  uVar5 = FUN_1800d0760((byte *)"Bloom",(byte *)(param_1 + 0x41));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         (**(uint **)(param_1 + 0x38) & 0xfffffffd) + (uint)*(byte *)(param_1 + 0x41) * 2;
  }
  uVar5 = FUN_1800d0760((byte *)"LocalExposure",(byte *)(param_1 + 0x42));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         (**(uint **)(param_1 + 0x38) & 0xfffffffb) + (uint)*(byte *)(param_1 + 0x42) * 4;
  }
  uVar5 = FUN_1800d0760((byte *)"AntiAliasing",(byte *)(param_1 + 0x43));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         (**(uint **)(param_1 + 0x38) & 0xfffffff7) + (uint)*(byte *)(param_1 + 0x43) * 8;
  }
  uVar5 = FUN_1800d0760((byte *)"TemporalAA",(byte *)(param_1 + 0x44));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffffffef | (uint)*(byte *)(param_1 + 0x44) << 4;
  }
  uVar5 = FUN_1800d0760((byte *)"AmbientCubemap",(byte *)(param_1 + 0x45));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffffffdf | (uint)*(byte *)(param_1 + 0x45) << 5;
  }
  uVar5 = FUN_1800d0760((byte *)"EyeAdaptation",(byte *)(param_1 + 0x46));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffffffbf | (uint)*(byte *)(param_1 + 0x46) << 6;
  }
  uVar5 = FUN_1800d0760((byte *)0x180134d1f,(byte *)(param_1 + 0x47));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffffff7f | (uint)*(byte *)(param_1 + 0x47) << 7;
  }
  uVar5 = FUN_1800d0760((byte *)"Vignette",(byte *)(param_1 + 0x48));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfffffeff | (uint)*(byte *)(param_1 + 0x48) << 8;
  }
  uVar5 = FUN_1800d0760((byte *)0x180134da3,(byte *)(param_1 + 0x49));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfffffdff | (uint)*(byte *)(param_1 + 0x49) << 9;
  }
  uVar5 = FUN_1800d0760((byte *)"Decals",(byte *)(param_1 + 0x4a));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfffffbff | (uint)*(byte *)(param_1 + 0x4a) << 10;
  }
  uVar5 = FUN_1800d0760((byte *)"OnScreenDebug",(byte *)(param_1 + 0x4b));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfffff7ff | (uint)*(byte *)(param_1 + 0x4b) << 0xb;
  }
  uVar5 = FUN_1800d0760((byte *)"VisualizeNanite",(byte *)(param_1 + 0x4c));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffffefff | (uint)*(byte *)(param_1 + 0x4c) << 0xc;
  }
  uVar5 = FUN_1800d0760((byte *)"VisualizeLumen",(byte *)(param_1 + 0x4d));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffffdfff | (uint)*(byte *)(param_1 + 0x4d) << 0xd;
  }
  uVar5 = FUN_1800d0760((byte *)"VisualizeSubstrate",(byte *)(param_1 + 0x4e));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffffbfff | (uint)*(byte *)(param_1 + 0x4e) << 0xe;
  }
  uVar5 = FUN_1800d0760((byte *)"VisualizeGroom",(byte *)(param_1 + 0x4f));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffff7fff | (uint)*(byte *)(param_1 + 0x4f) << 0xf;
  }
  uVar5 = FUN_1800d0760((byte *)"VisualizeVirtualShadowMap",(byte *)(param_1 + 0x50));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfffeffff | (uint)*(byte *)(param_1 + 0x50) << 0x10;
  }
  uVar5 = FUN_1800d0760((byte *)"PointLights",(byte *)(param_1 + 0x51));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfffdffff | (uint)*(byte *)(param_1 + 0x51) << 0x11;
  }
  uVar5 = FUN_1800d0760((byte *)"SpotLights",(byte *)(param_1 + 0x52));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfffbffff | (uint)*(byte *)(param_1 + 0x52) << 0x12;
  }
  uVar5 = FUN_1800d0760((byte *)"RectLights",(byte *)(param_1 + 0x53));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfff7ffff | (uint)*(byte *)(param_1 + 0x53) << 0x13;
  }
  uVar5 = FUN_1800d0760((byte *)"DepthOfField",(byte *)(param_1 + 0x54));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffefffff | (uint)*(byte *)(param_1 + 0x54) << 0x14;
  }
  uVar5 = FUN_1800d0760((byte *)"MotionBlur",(byte *)(param_1 + 0x55));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffdfffff | (uint)*(byte *)(param_1 + 0x55) << 0x15;
  }
  uVar5 = FUN_1800d0760((byte *)"CameraInterpolation",(byte *)(param_1 + 0x56));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xffbfffff | (uint)*(byte *)(param_1 + 0x56) << 0x16;
  }
  uVar5 = FUN_1800d0760((byte *)"ToneCurve",(byte *)(param_1 + 0x57));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xff7fffff | (uint)*(byte *)(param_1 + 0x57) << 0x17;
  }
  uVar5 = FUN_1800d0760((byte *)"SeparateTranslucency",(byte *)(param_1 + 0x58));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfeffffff | *(int *)(param_1 + 0x58) << 0x18;
  }
  uVar5 = FUN_1800d0760((byte *)"ScreenPercentage",(byte *)(param_1 + 0x59));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfdffffff | (uint)*(byte *)(param_1 + 0x59) << 0x19;
  }
  uVar5 = FUN_1800d0760((byte *)"ReflectionEnvironment",(byte *)(param_1 + 0x5a));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xfbffffff | (uint)*(byte *)(param_1 + 0x5a) << 0x1a;
  }
  uVar5 = FUN_1800d0760((byte *)"Specular",(byte *)(param_1 + 0x5b));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xf7ffffff | (uint)*(byte *)(param_1 + 0x5b) << 0x1b;
  }
  uVar5 = FUN_1800d0760((byte *)"ScreenSpaceReflections",(byte *)(param_1 + 0x5c));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xefffffff | *(int *)(param_1 + 0x5c) << 0x1c;
  }
  uVar5 = FUN_1800d0760((byte *)"LumenReflections",(byte *)(param_1 + 0x5d));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xdfffffff | (uint)*(byte *)(param_1 + 0x5d) << 0x1d;
  }
  uVar5 = FUN_1800d0760((byte *)"ContactShadows",(byte *)(param_1 + 0x5e));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0xbfffffff | (uint)*(byte *)(param_1 + 0x5e) << 0x1e;
  }
  uVar5 = FUN_1800d0760((byte *)"RayTracedDistanceFieldShadows",(byte *)(param_1 + 0x5f));
  if ((char)uVar5 != '\0') {
    **(uint **)(param_1 + 0x38) =
         **(uint **)(param_1 + 0x38) & 0x7fffffff | (uint)*(byte *)(param_1 + 0x5f) << 0x1f;
  }
  uVar5 = FUN_1800d0760((byte *)"CapsuleShadows",(byte *)(param_1 + 0x60));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffffffe | (uint)*(byte *)(param_1 + 0x60)
    ;
  }
  uVar5 = FUN_1800d0760((byte *)"VolumetricLightmap",(byte *)(param_1 + 0x61));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         (*(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffffffd) +
         (uint)*(byte *)(param_1 + 0x61) * 2;
  }
  uVar5 = FUN_1800d0760((byte *)"IndirectLightingCache",(byte *)(param_1 + 0x62));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         (*(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffffffb) +
         (uint)*(byte *)(param_1 + 0x62) * 4;
  }
  uVar5 = FUN_1800d0760((byte *)"TexturedLightProfiles",(byte *)(param_1 + 99));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         (*(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffffff7) +
         (uint)*(byte *)(param_1 + 99) * 8;
  }
  uVar5 = FUN_1800d0760((byte *)"LightFunctions",(byte *)(param_1 + 100));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffffffef |
         (uint)*(byte *)(param_1 + 100) << 4;
  }
  uVar5 = FUN_1800d0760((byte *)"NaniteMeshes",(byte *)(param_1 + 0x65));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffffffdf |
         (uint)*(byte *)(param_1 + 0x65) << 5;
  }
  FUN_1800c5d70();
  FUN_1800c6050(0.0,-1.0);
  FUN_1800c6330();
  uVar5 = FUN_1800d0760((byte *)"InstancedStaticMeshes",(byte *)(param_1 + 0x66));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffffffbf |
         (uint)*(byte *)(param_1 + 0x66) << 6;
  }
  uVar5 = FUN_1800d0760((byte *)"InstancedFoliage",(byte *)(param_1 + 0x67));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffffff7f |
         (uint)*(byte *)(param_1 + 0x67) << 7;
  }
  uVar5 = FUN_1800d0760((byte *)"InstancedGrass",(byte *)(param_1 + 0x68));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffffeff |
         (uint)*(byte *)(param_1 + 0x68) << 8;
  }
  uVar5 = FUN_1800d0760((byte *)"DynamicShadows",(byte *)(param_1 + 0x69));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffffdff |
         (uint)*(byte *)(param_1 + 0x69) << 9;
  }
  uVar5 = FUN_1800d0760((byte *)"Particles",(byte *)(param_1 + 0x6a));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffffbff |
         (uint)*(byte *)(param_1 + 0x6a) << 10;
  }
  uVar5 = FUN_1800d0760((byte *)"SkeletalMeshes",(byte *)(param_1 + 0x6b));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffff7ff |
         (uint)*(byte *)(param_1 + 0x6b) << 0xb;
  }
  uVar5 = FUN_1800d0760((byte *)0x180133a6c,(byte *)(param_1 + 0x6c));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffffefff |
         (uint)*(byte *)(param_1 + 0x6c) << 0xc;
  }
  uVar5 = FUN_1800d0760(&DAT_180136611,(byte *)(param_1 + 0x6d));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffffdfff |
         (uint)*(byte *)(param_1 + 0x6d) << 0xd;
  }
  uVar5 = FUN_1800d0760((byte *)0x1801354b2,(byte *)(param_1 + 0x6e));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffffbfff |
         (uint)*(byte *)(param_1 + 0x6e) << 0xe;
  }
  uVar5 = FUN_1800d0760((byte *)"DeferredLighting",(byte *)(param_1 + 0x6f));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffff7fff |
         (uint)*(byte *)(param_1 + 0x6f) << 0xf;
  }
  uVar5 = FUN_1800d0760((byte *)0x18013445d,(byte *)(param_1 + 0x70));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffeffff |
         (uint)*(byte *)(param_1 + 0x70) << 0x10;
  }
  uVar5 = FUN_1800d0760((byte *)"Landscape",(byte *)(param_1 + 0x71));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffdffff |
         (uint)*(byte *)(param_1 + 0x71) << 0x11;
  }
  uVar5 = FUN_1800d0760((byte *)0x1801353ea,(byte *)(param_1 + 0x72));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfffbffff |
         (uint)*(byte *)(param_1 + 0x72) << 0x12;
  }
  uVar5 = FUN_1800d0760((byte *)0x1801359ef,(byte *)(param_1 + 0x73));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xfff7ffff |
         (uint)*(byte *)(param_1 + 0x73) << 0x13;
  }
  uVar5 = FUN_1800d0760(&DAT_18013630b,(byte *)(param_1 + 0x74));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffefffff |
         (uint)*(byte *)(param_1 + 0x74) << 0x14;
  }
  uVar5 = FUN_1800d0760((byte *)"LightShafts",(byte *)(param_1 + 0x75));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffdfffff |
         (uint)*(byte *)(param_1 + 0x75) << 0x15;
  }
  uVar5 = FUN_1800d0760((byte *)"Atmosphere",(byte *)(param_1 + 0x76));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xffbfffff |
         (uint)*(byte *)(param_1 + 0x76) << 0x16;
  }
  uVar5 = FUN_1800d0760((byte *)"TextRender",(byte *)(param_1 + 0x77));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xff7fffff |
         (uint)*(byte *)(param_1 + 0x77) << 0x17;
  }
  uVar5 = FUN_1800d0760((byte *)"DistanceCulledPrimitives",(byte *)(param_1 + 0x7b));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xf7ffffff |
         (uint)*(byte *)(param_1 + 0x7b) << 0x1b;
  }
  uVar5 = FUN_1800d0760((byte *)"SkyLighting",(byte *)(param_1 + 0x7c));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xefffffff |
         *(int *)(param_1 + 0x7c) << 0x1c;
  }
  uVar5 = FUN_1800d0760((byte *)"Paper2DSprites",(byte *)(param_1 + 0x7d));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xdfffffff |
         (uint)*(byte *)(param_1 + 0x7d) << 0x1d;
  }
  uVar5 = FUN_1800d0760((byte *)"ScreenSpaceAO",(byte *)(param_1 + 0x7e));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0xbfffffff |
         (uint)*(byte *)(param_1 + 0x7e) << 0x1e;
  }
  uVar5 = FUN_1800d0760((byte *)"DistanceFieldAO",(byte *)(param_1 + 0x7f));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 4) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 4) & 0x7fffffff |
         (uint)*(byte *)(param_1 + 0x7f) << 0x1f;
  }
  uVar5 = FUN_1800d0760((byte *)"LumenGlobalIllumination",(byte *)(param_1 + 0x80));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xfffffffe | (uint)*(byte *)(param_1 + 0x80)
    ;
  }
  uVar5 = FUN_1800d0760((byte *)"VolumetricFog",(byte *)(param_1 + 0x81));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         (*(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xfffffffd) +
         (uint)*(byte *)(param_1 + 0x81) * 2;
  }
  uVar5 = FUN_1800d0760((byte *)"WidgetComponents",(byte *)(param_1 + 0x82));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         (*(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xfffffffb) +
         (uint)*(byte *)(param_1 + 0x82) * 4;
  }
  uVar5 = FUN_1800d0760((byte *)"MediaPlanes",(byte *)(param_1 + 0x83));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         (*(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xfffffff7) +
         (uint)*(byte *)(param_1 + 0x83) * 8;
  }
  uVar5 = FUN_1800d0760((byte *)"PathTracing",(byte *)(param_1 + 0x84));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xffffffef |
         (uint)*(byte *)(param_1 + 0x84) << 4;
  }
  uVar5 = FUN_1800d0760((byte *)"VisualizeCalibrationColor",(byte *)(param_1 + 0x85));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xffffffdf |
         (uint)*(byte *)(param_1 + 0x85) << 5;
  }
  uVar5 = FUN_1800d0760((byte *)"VisualizeCalibrationGrayscale",(byte *)(param_1 + 0x86));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xffffffbf |
         (uint)*(byte *)(param_1 + 0x86) << 6;
  }
  uVar5 = FUN_1800d0760((byte *)"VisualizeCalibrationCustom",(byte *)(param_1 + 0x87));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xffffff7f |
         (uint)*(byte *)(param_1 + 0x87) << 7;
  }
  uVar5 = FUN_1800d0760((byte *)"LumenScreenTraces",(byte *)(param_1 + 0x88));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xfffffeff |
         (uint)*(byte *)(param_1 + 0x88) << 8;
  }
  uVar5 = FUN_1800d0760((byte *)"LumenDetailTraces",(byte *)(param_1 + 0x89));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xfffffdff |
         (uint)*(byte *)(param_1 + 0x89) << 9;
  }
  uVar5 = FUN_1800d0760((byte *)"LumenGlobalTraces",(byte *)(param_1 + 0x8a));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xfffffbff |
         (uint)*(byte *)(param_1 + 0x8a) << 10;
  }
  uVar5 = FUN_1800d0760((byte *)"LumenFarFieldTraces",(byte *)(param_1 + 0x8b));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xfffff7ff |
         (uint)*(byte *)(param_1 + 0x8b) << 0xb;
  }
  uVar5 = FUN_1800d0760((byte *)"LumenSecondaryBounces",(byte *)(param_1 + 0x8c));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xffffefff |
         (uint)*(byte *)(param_1 + 0x8c) << 0xc;
  }
  uVar5 = FUN_1800d0760((byte *)"LumenShortRangeAmbientOcclusion",(byte *)(param_1 + 0x8d));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xffffdfff |
         (uint)*(byte *)(param_1 + 0x8d) << 0xd;
  }
  uVar5 = FUN_1800d0760((byte *)"ShaderPrint",(byte *)(param_1 + 0x8e));
  if ((char)uVar5 != '\0') {
    *(uint *)(*(longlong *)(param_1 + 0x38) + 8) =
         *(uint *)(*(longlong *)(param_1 + 0x38) + 8) & 0xffffbfff |
         (uint)*(byte *)(param_1 + 0x8e) << 0xe;
  }
  FUN_1800c5d70();
  local_70 = 0;
  cVar4 = FUN_1800cfa40((byte *)"Restore To Defaults",&local_70);
  if (cVar4 != '\0') {
    (**(code **)(param_1 + 0x108))(3,1,*(undefined8 *)(param_1 + 0x38));
    *(undefined4 *)((longlong)DAT_18016e364 + *(longlong *)(param_1 + 0x30)) = 3;
    FUN_180079c20(param_1 + 0x90,3);
    lVar6 = (longlong)DAT_18016e368;
    lVar1 = *(longlong *)(param_1 + 0x30);
    uVar2 = *(undefined8 *)(param_1 + 0x110);
    *(undefined4 *)(lVar1 + 8 + lVar6) = *(undefined4 *)(param_1 + 0x118);
    *(undefined8 *)(lVar1 + lVar6) = uVar2;
    FUN_18001eed0((byte *)&local_70,(uint *)(lVar6 + *(longlong *)(param_1 + 0x30)));
    *(undefined8 *)(param_1 + 0x40) = local_70;
    *(undefined8 *)(param_1 + 0x48) = uStack_68;
    *(undefined8 *)(param_1 + 0x50) = local_60;
    *(undefined8 *)(param_1 + 0x58) = uStack_58;
    *(undefined8 *)(param_1 + 0x60) = local_50;
    *(undefined8 *)(param_1 + 0x68) = uStack_48;
    *(undefined8 *)(param_1 + 0x70) = local_40;
    *(ulonglong *)(param_1 + 0x78) = CONCAT17(uStack_31,uStack_38);
    *(ulonglong *)(param_1 + 0x7f) = CONCAT71(uStack_30,uStack_31);
    *(undefined8 *)(param_1 + 0x87) = uStack_29;
  }
  if (DAT_180166c40 == (local_20 ^ (ulonglong)auStack_98)) {
    return;
  }
  FUN_18011a9e0(local_20 ^ (ulonglong)auStack_98);
  pcVar3 = (code *)swi(3);
  (*pcVar3)();
  return;
}


