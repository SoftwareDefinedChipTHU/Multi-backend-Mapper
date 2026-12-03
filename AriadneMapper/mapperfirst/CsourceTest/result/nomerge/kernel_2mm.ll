; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_kernel_2mm_19266_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\kernel_2mm.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

@A = dso_local global [10 x [10 x i32]] zeroinitializer, align 16
@B = dso_local global [10 x [10 x i32]] zeroinitializer, align 16
@tmp = dso_local global [10 x [10 x i32]] zeroinitializer, align 16
@D = dso_local global [10 x [10 x i32]] zeroinitializer, align 16
@C = dso_local global [10 x [10 x i32]] zeroinitializer, align 16

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @kernel_2mm(i32 noundef %0, i32 noundef %1) #0 {
  %3 = steeroutdata predicted gen i32 0, i32 1
  %4 = steeroutdata predicted gen i32 0, i32 1
  br label %.preheader3

.preheader3:                                      ; preds = %42, %2
  %5 = philoopdatapath pred %44, i32 [ %0, %2 ], [ %5, %42 ]
  %.024 = philoopdatapath pred %44, i32 [ %3, %2 ], [ %43, %42 ]
  %6 = philooppred i1 %44, i32 1, i32 %41
  %7 = steeroutdata predicted gen i32 0, i32 %.024
  br label %.preheader2

.preheader1:                                      ; preds = %42
  br label %.preheader

.preheader2:                                      ; preds = %35, %.preheader3
  %8 = philoopdatapath pred %40, i32 [ %.024, %.preheader3 ], [ %8, %35 ]
  %9 = philoopdatapath pred %40, i32 [ %5, %.preheader3 ], [ %9, %35 ]
  %.033 = philoopdatapath pred %40, i32 [ %7, %.preheader3 ], [ %39, %35 ]
  %10 = philooppred i1 %40, i32 %6, i32 %38
  %11 = steeroutdata predicted gen i32 0, i32 %.033
  br label %12

12:                                               ; preds = %12, %.preheader2
  %.012 = philoopdatapath pred %31, i32 [ %11, %.preheader2 ], [ %29, %12 ]
  %13 = philoopdatapath pred %31, i32 [ %8, %.preheader2 ], [ %13, %12 ]
  %14 = philoopdatapath pred %31, i32 [ %9, %.preheader2 ], [ %14, %12 ]
  %15 = philoopdatapath pred %31, i32 [ %.033, %.preheader2 ], [ %15, %12 ]
  %.051 = philoopdatapath pred %31, i32 [ %11, %.preheader2 ], [ %30, %12 ]
  %16 = philooppred i1 %31, i32 %.033, i32 %27
  %17 = philooppred i1 %31, i32 %.033, i32 %22
  %18 = sext i32 %13 to i64
  %19 = getelementptr inbounds [10 x [10 x i32]], ptr @A, i64 0, i64 %18
  %20 = sext i32 %.051 to i64
  %21 = getelementptr inbounds [10 x i32], ptr %19, i64 0, i64 %20
  %22 = predload i32 ptr %21, i32 %17
  %23 = mul nsw i32 %14, %22
  %24 = getelementptr inbounds [10 x [10 x i32]], ptr @B, i64 0, i64 %20
  %25 = sext i32 %15 to i64
  %26 = getelementptr inbounds [10 x i32], ptr %24, i64 0, i64 %25
  %27 = predload i32 ptr %26, i32 %16
  %28 = mul nsw i32 %23, %27
  %29 = add nsw i32 %.012, %28
  %30 = add nsw i32 %.051, 1
  %31 = icmp slt i32 %30, 10
  %32 = steeroutdata reverse i64 %18, i1 %31
  %33 = steeroutdata reverse i64 %25, i1 %31
  %34 = steeroutdata reverse i32 %29, i1 %31
  br i1 %31, label %12, label %35

35:                                               ; preds = %12
  %36 = getelementptr inbounds [10 x [10 x i32]], ptr @tmp, i64 0, i64 %32
  %37 = getelementptr inbounds [10 x i32], ptr %36, i64 0, i64 %33
  %38 = predstore i32 %34, ptr %37, i32 %10
  %39 = add nsw i32 %.033, 1
  %40 = icmp slt i32 %39, 10
  %41 = steeroutpred reverse i32 %38, i1 %40
  br i1 %40, label %.preheader2, label %42

42:                                               ; preds = %35
  %43 = add nsw i32 %.024, 1
  %44 = icmp slt i32 %43, 10
  %45 = steeroutpred reverse i32 %41, i1 %44
  br i1 %44, label %.preheader3, label %.preheader1

.preheader:                                       ; preds = %84, %.preheader1
  %46 = philoopdatapath pred %86, i32 [ %1, %.preheader1 ], [ %46, %84 ]
  %.18 = philoopdatapath pred %86, i32 [ %4, %.preheader1 ], [ %85, %84 ]
  %47 = philooppred i1 %86, i32 %45, i32 %83
  %48 = steeroutdata predicted gen i32 0, i32 %.18
  br label %49

49:                                               ; preds = %79, %.preheader
  %50 = philoopdatapath pred %82, i32 [ %.18, %.preheader ], [ %50, %79 ]
  %51 = philoopdatapath pred %82, i32 [ %46, %.preheader ], [ %51, %79 ]
  %.047 = philoopdatapath pred %82, i32 [ %48, %.preheader ], [ %81, %79 ]
  %52 = philooppred i1 %82, i32 %.18, i32 %80
  %53 = philooppred i1 %82, i32 %47, i32 %78
  %54 = steeroutdata predicted gen i32 0, i32 %.047
  %55 = sext i32 %50 to i64
  %56 = getelementptr inbounds [10 x [10 x i32]], ptr @D, i64 0, i64 %55
  %57 = sext i32 %.047 to i64
  %58 = getelementptr inbounds [10 x i32], ptr %56, i64 0, i64 %57
  %59 = predload i32 ptr %58, i32 %52
  %60 = mul nsw i32 %59, %51
  br label %61

61:                                               ; preds = %61, %49
  %.06 = philoopdatapath pred %76, i32 [ %60, %49 ], [ %74, %61 ]
  %62 = philoopdatapath pred %76, i64 [ %55, %49 ], [ %62, %61 ]
  %63 = philoopdatapath pred %76, i64 [ %57, %49 ], [ %63, %61 ]
  %.165 = philoopdatapath pred %76, i32 [ %54, %49 ], [ %75, %61 ]
  %64 = philooppred i1 %76, i32 %.047, i32 %72
  %65 = philooppred i1 %76, i32 %53, i32 %69
  %66 = getelementptr inbounds [10 x [10 x i32]], ptr @tmp, i64 0, i64 %62
  %67 = sext i32 %.165 to i64
  %68 = getelementptr inbounds [10 x i32], ptr %66, i64 0, i64 %67
  %69 = predload i32 ptr %68, i32 %65
  %70 = getelementptr inbounds [10 x [10 x i32]], ptr @C, i64 0, i64 %67
  %71 = getelementptr inbounds [10 x i32], ptr %70, i64 0, i64 %63
  %72 = predload i32 ptr %71, i32 %64
  %73 = mul nsw i32 %69, %72
  %74 = add nsw i32 %.06, %73
  %75 = add nsw i32 %.165, 1
  %76 = icmp slt i32 %75, 10
  %77 = steeroutdata reverse i32 %74, i1 %76
  %78 = steeroutpred reverse i32 %69, i1 %76
  br i1 %76, label %61, label %79

79:                                               ; preds = %61
  %80 = predstore i32 %77, ptr %58, i32 %59
  %81 = add nsw i32 %.047, 1
  %82 = icmp slt i32 %81, 10
  %83 = steeroutpred reverse i32 %78, i1 %82
  br i1 %82, label %49, label %84

84:                                               ; preds = %79
  %85 = add nsw i32 %.18, 1
  %86 = icmp slt i32 %85, 10
  %87 = steeroutpred reverse i32 %83, i1 %86
  br i1 %86, label %.preheader, label %88

88:                                               ; preds = %84
  ret i32 0
}

attributes #0 = { noinline nounwind uwtable "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="x86-64" "target-features"="+cmov,+cx8,+fxsr,+mmx,+sse,+sse2,+x87" "tune-cpu"="generic" }

!llvm.module.flags = !{!0, !1, !2, !3}
!llvm.ident = !{!4}

!0 = !{i32 1, !"wchar_size", i32 2}
!1 = !{i32 8, !"PIC Level", i32 2}
!2 = !{i32 7, !"uwtable", i32 2}
!3 = !{i32 1, !"MaxTLSAlign", i32 65536}
!4 = !{!"clang version 20.1.4"}
