; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_autodecoder_19223_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\autodecoder.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

%struct.adpcm_state = type { i16, i8 }

@stepsizeTable = internal global [89 x i32] [i32 7, i32 8, i32 9, i32 10, i32 11, i32 12, i32 13, i32 14, i32 16, i32 17, i32 19, i32 21, i32 23, i32 25, i32 28, i32 31, i32 34, i32 37, i32 41, i32 45, i32 50, i32 55, i32 60, i32 66, i32 73, i32 80, i32 88, i32 97, i32 107, i32 118, i32 130, i32 143, i32 157, i32 173, i32 190, i32 209, i32 230, i32 253, i32 279, i32 307, i32 337, i32 371, i32 408, i32 449, i32 494, i32 544, i32 598, i32 658, i32 724, i32 796, i32 876, i32 963, i32 1060, i32 1166, i32 1282, i32 1411, i32 1552, i32 1707, i32 1878, i32 2066, i32 2272, i32 2499, i32 2749, i32 3024, i32 3327, i32 3660, i32 4026, i32 4428, i32 4871, i32 5358, i32 5894, i32 6484, i32 7132, i32 7845, i32 8630, i32 9493, i32 10442, i32 11487, i32 12635, i32 13899, i32 15289, i32 16818, i32 18500, i32 20350, i32 22385, i32 24623, i32 27086, i32 29794, i32 32767], align 16
@indexTable = internal global [16 x i32] [i32 -1, i32 -1, i32 -1, i32 -1, i32 2, i32 4, i32 6, i32 8, i32 -1, i32 -1, i32 -1, i32 -1, i32 2, i32 4, i32 6, i32 8], align 16

; Function Attrs: noinline nounwind uwtable
define dso_local void @adpcm_decoder(ptr noalias %0, ptr noalias %1, i32 noundef %2, ptr noalias %3) #0 {
  %5 = load i16, ptr %3, align 2
  %6 = sext i16 %5 to i32
  %7 = getelementptr inbounds nuw %struct.adpcm_state, ptr %3, i32 0, i32 1
  %8 = predload i8 ptr %7, i16 %5
  %9 = sext i8 %8 to i32
  %10 = sext i32 %9 to i64
  %11 = getelementptr inbounds [89 x i32], ptr @stepsizeTable, i64 0, i64 %10
  %12 = predload i32 ptr %11, i8 %8
  %13 = icmp sle i32 %2, 0
  %14 = steeroutdata i32 %6, i1 %13
  %15 = steeroutdata i32 %9, i1 %13
  %16 = steeroutdata reverse i1 true, i1 %13
  br i1 %13, label %._crit_edge1, label %Flow3

._crit_edge1:                                     ; preds = %4
  %.pre = trunc nsw i32 %14 to i16
  br label %Flow3

Flow3:                                            ; preds = %._crit_edge1, %4
  %17 = phibranchdatapath pred %13, i32 [ %15, %._crit_edge1 ], [ undef, %4 ]
  %18 = phibranchdatapath pred %13, i16 [ %.pre, %._crit_edge1 ], [ undef, %4 ]
  %19 = phibranchdatapath pred %13, i1 [ false, %._crit_edge1 ], [ %16, %4 ]
  %20 = icmp eq i1 true, %19
  %21 = steeroutdata i32 0, i1 %20
  %22 = steeroutdata i32 undef, i1 %20
  %23 = steeroutdata i32 %2, i1 %20
  %24 = steeroutdata i32 %9, i1 %20
  %25 = steeroutdata ptr %0, i1 %20
  %26 = steeroutdata ptr %1, i1 %20
  %27 = steeroutdata i32 %12, i1 %20
  %28 = steeroutdata i32 %6, i1 %20
  %29 = steeroutdata reverse i32 %17, i1 %20
  %30 = steeroutdata reverse i16 %18, i1 %20
  %31 = steeroutdata predicted gen i32 1, i32 %12
  %32 = orpred reverse i32 %31, i32 0, i1 %20
  %33 = orpred i32 %31, i32 0, i1 %20
  br i1 %20, label %.lr.ph, label %Flow4

.lr.ph:                                           ; preds = %Flow3
  br label %37

Flow4:                                            ; preds = %._crit_edge, %Flow3
  %34 = phibranchdatapath pred %20, i32 [ %100, %._crit_edge ], [ %29, %Flow3 ]
  %35 = phibranchdatapath pred %20, i16 [ %101, %._crit_edge ], [ %30, %Flow3 ]
  %36 = phibranchpred i1 %20, i32 %102, i32 %32
  br label %103

37:                                               ; preds = %64, %.lr.ph
  %.09 = philoopdatapath pred %99, i32 [ %21, %.lr.ph ], [ %66, %64 ]
  %.017 = philoopdatapath pred %99, i32 [ %23, %.lr.ph ], [ %98, %64 ]
  %.026 = philoopdatapath pred %99, i32 [ %22, %.lr.ph ], [ %.1, %64 ]
  %.035 = philoopdatapath pred %99, i32 [ %24, %.lr.ph ], [ %.2, %64 ]
  %.054 = philoopdatapath pred %99, ptr [ %25, %.lr.ph ], [ %.16, %64 ]
  %.073 = philoopdatapath pred %99, ptr [ %26, %.lr.ph ], [ %96, %64 ]
  %.0122 = philoopdatapath pred %99, i32 [ %27, %.lr.ph ], [ %94, %64 ]
  %.0131 = philoopdatapath pred %99, i32 [ %28, %.lr.ph ], [ %.215, %64 ]
  %38 = philooppred i1 %99, i32 %33, i32 %97
  %39 = icmp ne i32 %.09, 0
  %.inv = xor i1 %39, true
  %40 = steeroutdata ptr %.054, i1 %.inv
  %41 = steeroutdata reverse i1 true, i1 %.inv
  %42 = steeroutdata predicted gen i32 1, i32 %38
  %43 = orpred reverse i32 %42, i32 0, i1 %.inv
  %44 = orpred i32 %42, i32 0, i1 %.inv
  br i1 %.inv, label %58, label %Flow

Flow:                                             ; preds = %58, %37
  %45 = phibranchdatapath pred %.inv, i32 [ %61, %58 ], [ undef, %37 ]
  %46 = phibranchdatapath pred %.inv, ptr [ %59, %58 ], [ undef, %37 ]
  %47 = phibranchdatapath pred %.inv, i32 [ %63, %58 ], [ undef, %37 ]
  %48 = phibranchdatapath pred %.inv, i1 [ false, %58 ], [ %41, %37 ]
  %49 = phibranchpred i1 %.inv, i8 %60, i32 %43
  %50 = icmp eq i1 true, %48
  %51 = steeroutdata i32 %.026, i1 %50
  %52 = steeroutdata ptr %.054, i1 %50
  %53 = steeroutdata reverse i32 %47, i1 %50
  %54 = steeroutdata reverse ptr %46, i1 %50
  %55 = steeroutdata reverse i32 %45, i1 %50
  br i1 %50, label %56, label %64

56:                                               ; preds = %Flow
  %57 = and i32 %51, 15
  br label %64

58:                                               ; preds = %37
  %59 = getelementptr inbounds nuw i8, ptr %40, i32 1
  %60 = predload i8 ptr %40, i32 %44
  %61 = sext i8 %60 to i32
  %62 = ashr i32 %61, 4
  %63 = and i32 %62, 15
  br label %Flow

64:                                               ; preds = %56, %Flow
  %.011 = phibranchdatapath pred %50, i32 [ %57, %56 ], [ %53, %Flow ]
  %.16 = phibranchdatapath pred %50, ptr [ %52, %56 ], [ %54, %Flow ]
  %.1 = phibranchdatapath pred %50, i32 [ %51, %56 ], [ %55, %Flow ]
  %65 = xor i1 %39, true
  %66 = zext i1 %65 to i32
  %67 = sext i32 %.011 to i64
  %68 = getelementptr inbounds [16 x i32], ptr @indexTable, i64 0, i64 %67
  %69 = predload i32 ptr %68, i8 %49
  %70 = add nsw i32 %.035, %69
  %71 = icmp slt i32 %70, 0
  %spec.select = select i1 %71, i32 0, i32 %70
  %72 = icmp sgt i32 %spec.select, 88
  %.2 = select i1 %72, i32 88, i32 %spec.select
  %73 = and i32 %.011, 8
  %74 = and i32 %.011, 7
  %75 = ashr i32 %.0122, 3
  %76 = and i32 %74, 4
  %77 = icmp ne i32 %76, 0
  %78 = add nsw i32 %75, %.0122
  %.08 = select i1 %77, i32 %78, i32 %75
  %79 = and i32 %74, 2
  %80 = icmp ne i32 %79, 0
  %81 = ashr i32 %.0122, 1
  %82 = add nsw i32 %.08, %81
  %.19 = select i1 %80, i32 %82, i32 %.08
  %83 = and i32 %74, 1
  %84 = icmp ne i32 %83, 0
  %85 = ashr i32 %.0122, 2
  %86 = add nsw i32 %.19, %85
  %.210 = select i1 %84, i32 %86, i32 %.19
  %87 = icmp ne i32 %73, 0
  %88 = sub nsw i32 %.0131, %.210
  %89 = add nsw i32 %.0131, %.210
  %.114 = select i1 %87, i32 %88, i32 %89
  %90 = icmp sgt i32 %.114, 32767
  %91 = icmp slt i32 %.114, -32768
  %spec.select1 = select i1 %91, i32 -32768, i32 %.114
  %.215 = select i1 %90, i32 32767, i32 %spec.select1
  %92 = sext i32 %.2 to i64
  %93 = getelementptr inbounds [89 x i32], ptr @stepsizeTable, i64 0, i64 %92
  %94 = predload i32 ptr %93, i32 %69
  %95 = trunc i32 %.215 to i16
  %96 = getelementptr inbounds nuw i16, ptr %.073, i32 1
  %97 = predstore i16 %95, ptr %.073, i32 %94
  %98 = add nsw i32 %.017, -1
  %99 = icmp sgt i32 %98, 0
  %100 = steeroutdata reverse i32 %.2, i1 %99
  %101 = steeroutdata reverse i16 %95, i1 %99
  %102 = steeroutpred reverse i32 %97, i1 %99
  br i1 %99, label %37, label %._crit_edge

._crit_edge:                                      ; preds = %64
  br label %Flow4

103:                                              ; preds = %Flow4
  %104 = predstore i16 %35, ptr %3, i32 %36
  %105 = trunc i32 %34 to i8
  %106 = predstore i8 %105, ptr %7, i32 %104
  ret void
}

attributes #0 = { noinline nounwind uwtable "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="x86-64" "target-features"="+cmov,+cx8,+fxsr,+mmx,+sse,+sse2,+x87" "tune-cpu"="generic" }

!llvm.module.flags = !{!0, !1, !2, !3}
!llvm.ident = !{!4}

!0 = !{i32 1, !"wchar_size", i32 2}
!1 = !{i32 8, !"PIC Level", i32 2}
!2 = !{i32 7, !"uwtable", i32 2}
!3 = !{i32 1, !"MaxTLSAlign", i32 65536}
!4 = !{!"clang version 20.1.4"}
