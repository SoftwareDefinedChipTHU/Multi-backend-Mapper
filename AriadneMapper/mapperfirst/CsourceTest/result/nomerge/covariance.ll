; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_covariance_19233_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\covariance.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

@data = dso_local global [32 x [32 x i32]] zeroinitializer, align 16
@mean = dso_local global [32 x i32] zeroinitializer, align 16
@symmat = dso_local global [32 x [32 x i32]] zeroinitializer, align 16

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @covariance(i32 noundef %0) #0 {
  %2 = steeroutdata predicted gen i32 0, i32 1
  %3 = steeroutdata predicted gen i32 0, i32 1
  %4 = steeroutdata predicted gen i32 0, i32 1
  br label %.preheader5

.preheader5:                                      ; preds = %22, %1
  %.033 = philoopdatapath pred %27, i32 [ %2, %1 ], [ %26, %22 ]
  %5 = philooppred i1 %27, i32 1, i32 %25
  %6 = philooppred i1 %27, i32 1, i32 %21
  %7 = steeroutdata predicted gen i32 0, i32 %.033
  br label %8

.preheader4:                                      ; preds = %22
  br label %.preheader3

8:                                                ; preds = %8, %.preheader5
  %.02 = philoopdatapath pred %18, i32 [ %7, %.preheader5 ], [ %16, %8 ]
  %9 = philoopdatapath pred %18, i32 [ %.033, %.preheader5 ], [ %9, %8 ]
  %.011 = philoopdatapath pred %18, i32 [ %7, %.preheader5 ], [ %17, %8 ]
  %10 = philooppred i1 %18, i32 %6, i32 %15
  %11 = sext i32 %.011 to i64
  %12 = getelementptr inbounds [32 x [32 x i32]], ptr @data, i64 0, i64 %11
  %13 = sext i32 %9 to i64
  %14 = getelementptr inbounds [32 x i32], ptr %12, i64 0, i64 %13
  %15 = predload i32 ptr %14, i32 %10
  %16 = add nsw i32 %.02, %15
  %17 = add nsw i32 %.011, 1
  %18 = icmp slt i32 %17, 32
  %19 = steeroutdata reverse i64 %13, i1 %18
  %20 = steeroutdata reverse i32 %16, i1 %18
  %21 = steeroutpred reverse i32 %15, i1 %18
  br i1 %18, label %8, label %22

22:                                               ; preds = %8
  %23 = sdiv i32 %20, 32
  %24 = getelementptr inbounds [32 x i32], ptr @mean, i64 0, i64 %19
  %25 = predstore i32 %23, ptr %24, i32 %5
  %26 = add nsw i32 %.033, 1
  %27 = icmp slt i32 %26, 32
  %28 = steeroutpred reverse i32 %21, i1 %27
  %29 = steeroutpred reverse i32 %25, i1 %27
  br i1 %27, label %.preheader5, label %.preheader4

.preheader3:                                      ; preds = %50, %.preheader4
  %.125 = philoopdatapath pred %52, i32 [ %3, %.preheader4 ], [ %51, %50 ]
  %30 = philooppred i1 %52, i32 %29, i32 %49
  %31 = philooppred i1 %52, i32 %28, i32 %48
  %32 = steeroutdata predicted gen i32 0, i32 %.125
  br label %33

.preheader2:                                      ; preds = %50
  br label %.preheader1

33:                                               ; preds = %33, %.preheader3
  %34 = philoopdatapath pred %47, i32 [ %.125, %.preheader3 ], [ %34, %33 ]
  %.144 = philoopdatapath pred %47, i32 [ %32, %.preheader3 ], [ %46, %33 ]
  %35 = philooppred i1 %47, i32 %30, i32 %43
  %36 = philooppred i1 %47, i32 %31, i32 %45
  %37 = sext i32 %34 to i64
  %38 = getelementptr inbounds [32 x [32 x i32]], ptr @data, i64 0, i64 %37
  %39 = sext i32 %.144 to i64
  %40 = getelementptr inbounds [32 x i32], ptr %38, i64 0, i64 %39
  %41 = predload i32 ptr %40, i32 %36
  %42 = getelementptr inbounds [32 x i32], ptr @mean, i64 0, i64 %39
  %43 = predload i32 ptr %42, i32 %35
  %44 = sub nsw i32 %41, %43
  %45 = predstore i32 %44, ptr %40, i32 %41
  %46 = add nsw i32 %.144, 1
  %47 = icmp slt i32 %46, 32
  %48 = steeroutpred reverse i32 %45, i1 %47
  %49 = steeroutpred reverse i32 %43, i1 %47
  br i1 %47, label %33, label %50

50:                                               ; preds = %33
  %51 = add nsw i32 %.125, 1
  %52 = icmp slt i32 %51, 32
  %53 = steeroutpred reverse i32 %48, i1 %52
  %54 = steeroutpred reverse i32 %49, i1 %52
  br i1 %52, label %.preheader3, label %.preheader2

.preheader1:                                      ; preds = %90, %.preheader2
  %.059 = philoopdatapath pred %92, i32 [ %4, %.preheader2 ], [ %91, %90 ]
  %55 = philooppred i1 %92, i32 %53, i32 %89
  br label %.preheader

.preheader:                                       ; preds = %80, %.preheader1
  %56 = philoopdatapath pred %88, i32 [ %.059, %.preheader1 ], [ %56, %80 ]
  %.068 = philoopdatapath pred %88, i32 [ %.059, %.preheader1 ], [ %87, %80 ]
  %57 = philooppred i1 %88, i32 %.059, i32 %86
  %58 = philooppred i1 %88, i32 %55, i32 %79
  %59 = steeroutdata predicted gen i32 0, i32 %.068
  br label %60

60:                                               ; preds = %60, %.preheader
  %.17 = philoopdatapath pred %75, i32 [ %59, %.preheader ], [ %73, %60 ]
  %61 = philoopdatapath pred %75, i32 [ %56, %.preheader ], [ %61, %60 ]
  %62 = philoopdatapath pred %75, i32 [ %.068, %.preheader ], [ %62, %60 ]
  %.26 = philoopdatapath pred %75, i32 [ %59, %.preheader ], [ %74, %60 ]
  %63 = philooppred i1 %75, i32 %58, i32 %71
  %64 = sext i32 %.26 to i64
  %65 = getelementptr inbounds [32 x [32 x i32]], ptr @data, i64 0, i64 %64
  %66 = sext i32 %61 to i64
  %67 = getelementptr inbounds [32 x i32], ptr %65, i64 0, i64 %66
  %68 = predload i32 ptr %67, i32 %63
  %69 = sext i32 %62 to i64
  %70 = getelementptr inbounds [32 x i32], ptr %65, i64 0, i64 %69
  %71 = predload i32 ptr %70, i32 %68
  %72 = mul nsw i32 %68, %71
  %73 = add nsw i32 %.17, %72
  %74 = add nsw i32 %.26, 1
  %75 = icmp slt i32 %74, 32
  %76 = steeroutdata reverse i64 %66, i1 %75
  %77 = steeroutdata reverse i64 %69, i1 %75
  %78 = steeroutdata reverse i32 %73, i1 %75
  %79 = steeroutpred reverse i32 %71, i1 %75
  br i1 %75, label %60, label %80

80:                                               ; preds = %60
  %81 = getelementptr inbounds [32 x [32 x i32]], ptr @symmat, i64 0, i64 %76
  %82 = getelementptr inbounds [32 x i32], ptr %81, i64 0, i64 %77
  %83 = predstore i32 %78, ptr %82, i32 %57
  %84 = getelementptr inbounds [32 x [32 x i32]], ptr @symmat, i64 0, i64 %77
  %85 = getelementptr inbounds [32 x i32], ptr %84, i64 0, i64 %76
  %86 = predstore i32 %78, ptr %85, i32 %83
  %87 = add nsw i32 %.068, 1
  %88 = icmp slt i32 %87, 32
  %89 = steeroutpred reverse i32 %79, i1 %88
  br i1 %88, label %.preheader, label %90

90:                                               ; preds = %80
  %91 = add nsw i32 %.059, 1
  %92 = icmp slt i32 %91, 32
  %93 = steeroutpred reverse i32 %89, i1 %92
  br i1 %92, label %.preheader1, label %94

94:                                               ; preds = %90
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
