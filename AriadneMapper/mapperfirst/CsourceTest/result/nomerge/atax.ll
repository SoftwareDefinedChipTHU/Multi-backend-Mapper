; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_atax_19537_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\atax.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

@A = dso_local global [20 x [20 x i32]] zeroinitializer, align 16

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @atax(ptr noalias %0, ptr noalias %1, ptr noalias %2) #0 {
  %4 = steeroutdata predicted gen i32 0, i32 1
  br label %5

5:                                                ; preds = %52, %3
  %6 = philoopdatapath pred %55, ptr [ %2, %3 ], [ %6, %52 ]
  %7 = philoopdatapath pred %55, ptr [ %0, %3 ], [ %7, %52 ]
  %8 = philoopdatapath pred %55, ptr [ %1, %3 ], [ %8, %52 ]
  %.025 = philoopdatapath pred %55, i32 [ %4, %3 ], [ %54, %52 ]
  %9 = philooppred i1 %55, i32 1, i32 %51
  %10 = philooppred i1 %55, i32 1, i32 %53
  %11 = steeroutdata predicted gen i32 0, i32 %.025
  %12 = steeroutdata predicted gen i32 0, i32 %.025
  %13 = sext i32 %.025 to i64
  %14 = getelementptr inbounds i32, ptr %6, i64 %13
  %15 = predload i32 ptr %14, i32 %10
  br label %16

.preheader:                                       ; preds = %16
  br label %35

16:                                               ; preds = %16, %5
  %.03 = philoopdatapath pred %30, i32 [ %15, %5 ], [ %28, %16 ]
  %17 = philoopdatapath pred %30, i64 [ %13, %5 ], [ %17, %16 ]
  %18 = philoopdatapath pred %30, ptr [ %7, %5 ], [ %18, %16 ]
  %.011 = philoopdatapath pred %30, i32 [ %12, %5 ], [ %29, %16 ]
  %19 = philooppred i1 %30, i32 %.025, i32 %26
  %20 = philooppred i1 %30, i32 %9, i32 %24
  %21 = getelementptr inbounds [20 x [20 x i32]], ptr @A, i64 0, i64 %17
  %22 = sext i32 %.011 to i64
  %23 = getelementptr inbounds [20 x i32], ptr %21, i64 0, i64 %22
  %24 = predload i32 ptr %23, i32 %20
  %25 = getelementptr inbounds i32, ptr %18, i64 %22
  %26 = predload i32 ptr %25, i32 %19
  %27 = mul nsw i32 %24, %26
  %28 = add nsw i32 %.03, %27
  %29 = add nsw i32 %.011, 1
  %30 = icmp slt i32 %29, 20
  %31 = steeroutdata reverse ptr %21, i1 %30
  %32 = steeroutdata reverse i32 %28, i1 %30
  %33 = steeroutpred reverse i32 %24, i1 %30
  %34 = steeroutpred reverse i32 %26, i1 %30
  br i1 %30, label %16, label %.preheader

35:                                               ; preds = %35, %.preheader
  %36 = philoopdatapath pred %50, ptr [ %8, %.preheader ], [ %36, %35 ]
  %37 = philoopdatapath pred %50, ptr [ %31, %.preheader ], [ %37, %35 ]
  %38 = philoopdatapath pred %50, i32 [ %32, %.preheader ], [ %38, %35 ]
  %.14 = philoopdatapath pred %50, i32 [ %11, %.preheader ], [ %49, %35 ]
  %39 = philooppred i1 %50, i32 %.025, i32 %48
  %40 = philooppred i1 %50, i32 %33, i32 %45
  %41 = sext i32 %.14 to i64
  %42 = getelementptr inbounds i32, ptr %36, i64 %41
  %43 = predload i32 ptr %42, i32 %39
  %44 = getelementptr inbounds [20 x i32], ptr %37, i64 0, i64 %41
  %45 = predload i32 ptr %44, i32 %40
  %46 = mul nsw i32 %45, %38
  %47 = add nsw i32 %43, %46
  %48 = predstore i32 %47, ptr %42, i32 %43
  %49 = add nsw i32 %.14, 1
  %50 = icmp slt i32 %49, 20
  %51 = steeroutpred reverse i32 %45, i1 %50
  br i1 %50, label %35, label %52

52:                                               ; preds = %35
  %53 = predstore i32 %32, ptr %14, i32 %15
  %54 = add nsw i32 %.025, 1
  %55 = icmp slt i32 %54, 20
  %56 = steeroutpred reverse i32 %53, i1 %55
  %57 = steeroutpred reverse i32 %51, i1 %55
  br i1 %55, label %5, label %58

58:                                               ; preds = %52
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
