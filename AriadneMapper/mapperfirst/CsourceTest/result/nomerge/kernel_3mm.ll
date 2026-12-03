; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_kernel_3mm_19272_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\kernel_3mm.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

@A = dso_local global [5 x [5 x i32]] zeroinitializer, align 16
@B = dso_local global [5 x [5 x i32]] zeroinitializer, align 16
@E = dso_local global [5 x [5 x i32]] zeroinitializer, align 16
@C = dso_local global [5 x [5 x i32]] zeroinitializer, align 16
@D = dso_local global [5 x [5 x i32]] zeroinitializer, align 16
@F = dso_local global [5 x [5 x i32]] zeroinitializer, align 16
@G = dso_local global [5 x [5 x i32]] zeroinitializer, align 16

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @kernel_3mm(i32 noundef %0) #0 {
  %2 = steeroutdata predicted gen i32 0, i32 1
  %3 = steeroutdata predicted gen i32 0, i32 1
  %4 = steeroutdata predicted gen i32 0, i32 1
  br label %.preheader7

.preheader7:                                      ; preds = %38, %1
  %.014 = philoopdatapath pred %40, i32 [ %2, %1 ], [ %39, %38 ]
  %5 = philooppred i1 %40, i32 1, i32 %37
  %6 = steeroutdata predicted gen i32 0, i32 %.014
  br label %.preheader6

.preheader5:                                      ; preds = %38
  br label %.preheader4

.preheader6:                                      ; preds = %31, %.preheader7
  %7 = philoopdatapath pred %36, i32 [ %.014, %.preheader7 ], [ %7, %31 ]
  %.023 = philoopdatapath pred %36, i32 [ %6, %.preheader7 ], [ %35, %31 ]
  %8 = philooppred i1 %36, i32 %5, i32 %34
  %9 = steeroutdata predicted gen i32 0, i32 %.023
  br label %10

10:                                               ; preds = %10, %.preheader6
  %.042 = philoopdatapath pred %27, i32 [ %9, %.preheader6 ], [ %26, %10 ]
  %11 = philoopdatapath pred %27, i32 [ %7, %.preheader6 ], [ %11, %10 ]
  %12 = philoopdatapath pred %27, i32 [ %.023, %.preheader6 ], [ %12, %10 ]
  %.081 = philoopdatapath pred %27, i32 [ %9, %.preheader6 ], [ %25, %10 ]
  %13 = philooppred i1 %27, i32 %.023, i32 %23
  %14 = philooppred i1 %27, i32 %.023, i32 %19
  %15 = sext i32 %11 to i64
  %16 = getelementptr inbounds [5 x [5 x i32]], ptr @A, i64 0, i64 %15
  %17 = sext i32 %.042 to i64
  %18 = getelementptr inbounds [5 x i32], ptr %16, i64 0, i64 %17
  %19 = predload i32 ptr %18, i32 %14
  %20 = getelementptr inbounds [5 x [5 x i32]], ptr @B, i64 0, i64 %17
  %21 = sext i32 %12 to i64
  %22 = getelementptr inbounds [5 x i32], ptr %20, i64 0, i64 %21
  %23 = predload i32 ptr %22, i32 %13
  %24 = mul nsw i32 %19, %23
  %25 = add nsw i32 %.081, %24
  %26 = add nsw i32 %.042, 1
  %27 = icmp slt i32 %26, 5
  %28 = steeroutdata reverse i64 %15, i1 %27
  %29 = steeroutdata reverse i64 %21, i1 %27
  %30 = steeroutdata reverse i32 %25, i1 %27
  br i1 %27, label %10, label %31

31:                                               ; preds = %10
  %32 = getelementptr inbounds [5 x [5 x i32]], ptr @E, i64 0, i64 %28
  %33 = getelementptr inbounds [5 x i32], ptr %32, i64 0, i64 %29
  %34 = predstore i32 %30, ptr %33, i32 %8
  %35 = add nsw i32 %.023, 1
  %36 = icmp slt i32 %35, 5
  %37 = steeroutpred reverse i32 %34, i1 %36
  br i1 %36, label %.preheader6, label %38

38:                                               ; preds = %31
  %39 = add nsw i32 %.014, 1
  %40 = icmp slt i32 %39, 5
  %41 = steeroutpred reverse i32 %37, i1 %40
  br i1 %40, label %.preheader7, label %.preheader5

.preheader4:                                      ; preds = %75, %.preheader5
  %.139 = philoopdatapath pred %77, i32 [ %3, %.preheader5 ], [ %76, %75 ]
  %42 = philooppred i1 %77, i32 1, i32 %74
  %43 = steeroutdata predicted gen i32 0, i32 %.139
  br label %.preheader3

.preheader2:                                      ; preds = %75
  br label %.preheader1

.preheader3:                                      ; preds = %68, %.preheader4
  %44 = philoopdatapath pred %73, i32 [ %.139, %.preheader4 ], [ %44, %68 ]
  %.068 = philoopdatapath pred %73, i32 [ %43, %.preheader4 ], [ %72, %68 ]
  %45 = philooppred i1 %73, i32 %42, i32 %71
  %46 = steeroutdata predicted gen i32 0, i32 %.068
  br label %47

47:                                               ; preds = %47, %.preheader3
  %.07 = philoopdatapath pred %64, i32 [ %46, %.preheader3 ], [ %62, %47 ]
  %48 = philoopdatapath pred %64, i32 [ %44, %.preheader3 ], [ %48, %47 ]
  %49 = philoopdatapath pred %64, i32 [ %.068, %.preheader3 ], [ %49, %47 ]
  %.055 = philoopdatapath pred %64, i32 [ %46, %.preheader3 ], [ %63, %47 ]
  %50 = philooppred i1 %64, i32 %.068, i32 %60
  %51 = philooppred i1 %64, i32 %.068, i32 %56
  %52 = sext i32 %48 to i64
  %53 = getelementptr inbounds [5 x [5 x i32]], ptr @C, i64 0, i64 %52
  %54 = sext i32 %.055 to i64
  %55 = getelementptr inbounds [5 x i32], ptr %53, i64 0, i64 %54
  %56 = predload i32 ptr %55, i32 %51
  %57 = getelementptr inbounds [5 x [5 x i32]], ptr @D, i64 0, i64 %54
  %58 = sext i32 %49 to i64
  %59 = getelementptr inbounds [5 x i32], ptr %57, i64 0, i64 %58
  %60 = predload i32 ptr %59, i32 %50
  %61 = mul nsw i32 %56, %60
  %62 = add nsw i32 %.07, %61
  %63 = add nsw i32 %.055, 1
  %64 = icmp slt i32 %63, 5
  %65 = steeroutdata reverse i64 %52, i1 %64
  %66 = steeroutdata reverse i64 %58, i1 %64
  %67 = steeroutdata reverse i32 %62, i1 %64
  br i1 %64, label %47, label %68

68:                                               ; preds = %47
  %69 = getelementptr inbounds [5 x [5 x i32]], ptr @F, i64 0, i64 %65
  %70 = getelementptr inbounds [5 x i32], ptr %69, i64 0, i64 %66
  %71 = predstore i32 %67, ptr %70, i32 %45
  %72 = add nsw i32 %.068, 1
  %73 = icmp slt i32 %72, 5
  %74 = steeroutpred reverse i32 %71, i1 %73
  br i1 %73, label %.preheader3, label %75

75:                                               ; preds = %68
  %76 = add nsw i32 %.139, 1
  %77 = icmp slt i32 %76, 5
  %78 = steeroutpred reverse i32 %74, i1 %77
  br i1 %77, label %.preheader4, label %.preheader2

.preheader1:                                      ; preds = %118, %.preheader2
  %.113 = philoopdatapath pred %120, i32 [ %4, %.preheader2 ], [ %119, %118 ]
  %79 = philooppred i1 %120, i32 %78, i32 %117
  %80 = philooppred i1 %120, i32 %41, i32 %116
  %81 = steeroutdata predicted gen i32 0, i32 %.113
  br label %.preheader

.preheader:                                       ; preds = %110, %.preheader1
  %82 = philoopdatapath pred %115, i32 [ %.113, %.preheader1 ], [ %82, %110 ]
  %.1712 = philoopdatapath pred %115, i32 [ %81, %.preheader1 ], [ %114, %110 ]
  %83 = philooppred i1 %115, i32 %.113, i32 %113
  %84 = philooppred i1 %115, i32 %79, i32 %109
  %85 = philooppred i1 %115, i32 %80, i32 %108
  %86 = steeroutdata predicted gen i32 0, i32 %.1712
  br label %87

87:                                               ; preds = %87, %.preheader
  %.211 = philoopdatapath pred %104, i32 [ %86, %.preheader ], [ %103, %87 ]
  %88 = philoopdatapath pred %104, i32 [ %82, %.preheader ], [ %88, %87 ]
  %89 = philoopdatapath pred %104, i32 [ %.1712, %.preheader ], [ %89, %87 ]
  %.1910 = philoopdatapath pred %104, i32 [ %86, %.preheader ], [ %102, %87 ]
  %90 = philooppred i1 %104, i32 %84, i32 %100
  %91 = philooppred i1 %104, i32 %85, i32 %96
  %92 = sext i32 %88 to i64
  %93 = getelementptr inbounds [5 x [5 x i32]], ptr @E, i64 0, i64 %92
  %94 = sext i32 %.211 to i64
  %95 = getelementptr inbounds [5 x i32], ptr %93, i64 0, i64 %94
  %96 = predload i32 ptr %95, i32 %91
  %97 = getelementptr inbounds [5 x [5 x i32]], ptr @F, i64 0, i64 %94
  %98 = sext i32 %89 to i64
  %99 = getelementptr inbounds [5 x i32], ptr %97, i64 0, i64 %98
  %100 = predload i32 ptr %99, i32 %90
  %101 = mul nsw i32 %96, %100
  %102 = add nsw i32 %.1910, %101
  %103 = add nsw i32 %.211, 1
  %104 = icmp slt i32 %103, 5
  %105 = steeroutdata reverse i64 %92, i1 %104
  %106 = steeroutdata reverse i64 %98, i1 %104
  %107 = steeroutdata reverse i32 %102, i1 %104
  %108 = steeroutpred reverse i32 %96, i1 %104
  %109 = steeroutpred reverse i32 %100, i1 %104
  br i1 %104, label %87, label %110

110:                                              ; preds = %87
  %111 = getelementptr inbounds [5 x [5 x i32]], ptr @G, i64 0, i64 %105
  %112 = getelementptr inbounds [5 x i32], ptr %111, i64 0, i64 %106
  %113 = predstore i32 %107, ptr %112, i32 %83
  %114 = add nsw i32 %.1712, 1
  %115 = icmp slt i32 %114, 5
  %116 = steeroutpred reverse i32 %108, i1 %115
  %117 = steeroutpred reverse i32 %109, i1 %115
  br i1 %115, label %.preheader, label %118

118:                                              ; preds = %110
  %119 = add nsw i32 %.113, 1
  %120 = icmp slt i32 %119, 5
  %121 = steeroutpred reverse i32 %116, i1 %120
  %122 = steeroutpred reverse i32 %117, i1 %120
  br i1 %120, label %.preheader1, label %123

123:                                              ; preds = %118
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
