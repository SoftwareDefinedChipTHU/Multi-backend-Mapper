; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_gemm_19246_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\gemm.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

; Function Attrs: noinline nounwind uwtable
define dso_local void @bbgemm(ptr noalias %0, ptr noalias %1, ptr noalias %2) #0 {
  %4 = steeroutdata predicted gen i32 0, i32 1
  br label %.preheader2

.preheader2:                                      ; preds = %70, %3
  %5 = philoopdatapath pred %72, ptr [ %0, %3 ], [ %5, %70 ]
  %6 = philoopdatapath pred %72, ptr [ %1, %3 ], [ %6, %70 ]
  %7 = philoopdatapath pred %72, ptr [ %2, %3 ], [ %7, %70 ]
  %.015 = philoopdatapath pred %72, i32 [ %4, %3 ], [ %71, %70 ]
  %8 = steeroutdata predicted gen i32 0, i32 %.015
  br label %.preheader1

.preheader1:                                      ; preds = %67, %.preheader2
  %9 = philoopdatapath pred %69, ptr [ %5, %.preheader2 ], [ %9, %67 ]
  %10 = philoopdatapath pred %69, i32 [ %.015, %.preheader2 ], [ %10, %67 ]
  %11 = philoopdatapath pred %69, ptr [ %6, %.preheader2 ], [ %11, %67 ]
  %12 = philoopdatapath pred %69, ptr [ %7, %.preheader2 ], [ %12, %67 ]
  %.04 = philoopdatapath pred %69, i32 [ %8, %.preheader2 ], [ %68, %67 ]
  %13 = steeroutdata predicted gen i32 0, i32 %.04
  br label %.preheader

.preheader:                                       ; preds = %64, %.preheader1
  %14 = philoopdatapath pred %66, i32 [ %.04, %.preheader1 ], [ %14, %64 ]
  %15 = philoopdatapath pred %66, ptr [ %9, %.preheader1 ], [ %15, %64 ]
  %16 = philoopdatapath pred %66, i32 [ %10, %.preheader1 ], [ %16, %64 ]
  %17 = philoopdatapath pred %66, ptr [ %11, %.preheader1 ], [ %17, %64 ]
  %18 = philoopdatapath pred %66, ptr [ %12, %.preheader1 ], [ %18, %64 ]
  %.033 = philoopdatapath pred %66, i32 [ %13, %.preheader1 ], [ %65, %64 ]
  %19 = steeroutdata predicted gen i32 0, i32 %.033
  br label %20

20:                                               ; preds = %61, %.preheader
  %21 = philoopdatapath pred %63, i32 [ %.033, %.preheader ], [ %21, %61 ]
  %22 = philoopdatapath pred %63, i32 [ %14, %.preheader ], [ %22, %61 ]
  %23 = philoopdatapath pred %63, ptr [ %15, %.preheader ], [ %23, %61 ]
  %24 = philoopdatapath pred %63, i32 [ %16, %.preheader ], [ %24, %61 ]
  %25 = philoopdatapath pred %63, ptr [ %17, %.preheader ], [ %25, %61 ]
  %26 = philoopdatapath pred %63, ptr [ %18, %.preheader ], [ %26, %61 ]
  %.042 = philoopdatapath pred %63, i32 [ %19, %.preheader ], [ %62, %61 ]
  %27 = philooppred i1 %63, i32 %.033, i32 %36
  %28 = steeroutdata predicted gen i32 0, i32 %.042
  %29 = mul nsw i32 %21, 8
  %30 = add nsw i32 %.042, %22
  %31 = mul nsw i32 %30, 8
  %32 = add nsw i32 %29, %.042
  %33 = add nsw i32 %32, %22
  %34 = sext i32 %33 to i64
  %35 = getelementptr inbounds i32, ptr %23, i64 %34
  %36 = predload i32 ptr %35, i32 %27
  br label %37

37:                                               ; preds = %37, %20
  %38 = philoopdatapath pred %60, i32 [ %31, %20 ], [ %38, %37 ]
  %39 = philoopdatapath pred %60, i32 [ %24, %20 ], [ %39, %37 ]
  %40 = philoopdatapath pred %60, ptr [ %25, %20 ], [ %40, %37 ]
  %41 = philoopdatapath pred %60, i32 [ %36, %20 ], [ %41, %37 ]
  %42 = philoopdatapath pred %60, i32 [ %29, %20 ], [ %42, %37 ]
  %43 = philoopdatapath pred %60, ptr [ %26, %20 ], [ %43, %37 ]
  %.021 = philoopdatapath pred %60, i32 [ %28, %20 ], [ %59, %37 ]
  %44 = philooppred i1 %60, i32 %.042, i32 %58
  %45 = philooppred i1 %60, i32 %.042, i32 %50
  %46 = add nsw i32 %38, %.021
  %47 = add nsw i32 %46, %39
  %48 = sext i32 %47 to i64
  %49 = getelementptr inbounds i32, ptr %40, i64 %48
  %50 = predload i32 ptr %49, i32 %45
  %51 = mul nsw i32 %41, %50
  %52 = add nsw i32 %42, %.021
  %53 = add nsw i32 %52, %39
  %54 = sext i32 %53 to i64
  %55 = getelementptr inbounds i32, ptr %43, i64 %54
  %56 = predload i32 ptr %55, i32 %44
  %57 = add nsw i32 %56, %51
  %58 = predstore i32 %57, ptr %55, i32 %56
  %59 = add nsw i32 %.021, 1
  %60 = icmp slt i32 %59, 4
  br i1 %60, label %37, label %61

61:                                               ; preds = %37
  %62 = add nsw i32 %.042, 1
  %63 = icmp slt i32 %62, 4
  br i1 %63, label %20, label %64

64:                                               ; preds = %61
  %65 = add nsw i32 %.033, 1
  %66 = icmp slt i32 %65, 8
  br i1 %66, label %.preheader, label %67

67:                                               ; preds = %64
  %68 = add nsw i32 %.04, 4
  %69 = icmp slt i32 %68, 8
  br i1 %69, label %.preheader1, label %70

70:                                               ; preds = %67
  %71 = add nsw i32 %.015, 4
  %72 = icmp slt i32 %71, 8
  br i1 %72, label %.preheader2, label %73

73:                                               ; preds = %70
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
