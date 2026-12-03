; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_triangular_19311_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\triangular.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

@y = dso_local global [100 x i32] zeroinitializer, align 16
@a = dso_local global [100 x [100 x i32]] zeroinitializer, align 16
@x = dso_local global [100 x i32] zeroinitializer, align 16

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @triangular(i32 noundef %0) #0 {
  %2 = steeroutdata predicted gen i32 99, i32 1
  br label %3

3:                                                ; preds = %39, %1
  %.014 = philoopdatapath pred %41, i32 [ %2, %1 ], [ %10, %39 ]
  %4 = philooppred i1 %41, i32 1, i32 %23
  %5 = philooppred i1 %41, i32 1, i32 %24
  %6 = philooppred i1 %41, i32 1, i32 %40
  %7 = sext i32 %.014 to i64
  %8 = getelementptr inbounds [100 x i32], ptr @y, i64 0, i64 %7
  %9 = predload i32 ptr %8, i32 %6
  %10 = sub nsw i32 %.014, 1
  %11 = icmp sge i32 %10, 0
  %12 = steeroutdata i64 %7, i1 %11
  %13 = steeroutdata i32 %9, i1 %11
  %14 = steeroutdata i32 %10, i1 %11
  %15 = steeroutdata reverse i32 %9, i1 %11
  %16 = steeroutdata predicted gen i32 1, i32 %5
  %17 = orpred reverse i32 %16, i32 0, i1 %11
  %18 = orpred i32 %16, i32 0, i1 %11
  %19 = steeroutdata predicted gen i32 1, i32 %4
  %20 = orpred reverse i32 %19, i32 0, i1 %11
  %21 = orpred i32 %19, i32 0, i1 %11
  br i1 %11, label %.lr.ph, label %Flow

.lr.ph:                                           ; preds = %3
  %.phi.trans.insert = getelementptr inbounds [100 x i32], ptr @x, i64 0, i64 %12
  %.pre = predload i32 ptr %.phi.trans.insert, i32 %18
  br label %25

Flow:                                             ; preds = %._crit_edge, %3
  %22 = phibranchdatapath pred %11, i32 [ %37, %._crit_edge ], [ %15, %3 ]
  %23 = phibranchpred i1 %11, i32 %38, i32 %20
  %24 = phibranchpred i1 %11, i32 %.pre, i32 %17
  br label %39

25:                                               ; preds = %25, %.lr.ph
  %.03 = philoopdatapath pred %36, i32 [ %13, %.lr.ph ], [ %34, %25 ]
  %26 = philoopdatapath pred %36, i64 [ %12, %.lr.ph ], [ %26, %25 ]
  %27 = philoopdatapath pred %36, i32 [ %.pre, %.lr.ph ], [ %27, %25 ]
  %.021 = philoopdatapath pred %36, i32 [ %14, %.lr.ph ], [ %35, %25 ]
  %28 = philooppred i1 %36, i32 %21, i32 %32
  %29 = sext i32 %.021 to i64
  %30 = getelementptr inbounds [100 x [100 x i32]], ptr @a, i64 0, i64 %29
  %31 = getelementptr inbounds [100 x i32], ptr %30, i64 0, i64 %26
  %32 = predload i32 ptr %31, i32 %28
  %33 = mul nsw i32 %32, %27
  %34 = sub nsw i32 %.03, %33
  %35 = sub nsw i32 %.021, 1
  %36 = icmp sge i32 %35, 0
  %37 = steeroutdata reverse i32 %34, i1 %36
  %38 = steeroutpred reverse i32 %32, i1 %36
  br i1 %36, label %25, label %._crit_edge

._crit_edge:                                      ; preds = %25
  br label %Flow

39:                                               ; preds = %Flow
  %40 = predstore i32 %22, ptr %8, i32 %9
  %41 = icmp sge i32 %10, 1
  %42 = steeroutpred reverse i32 %40, i1 %41
  %43 = steeroutpred reverse i32 %24, i1 %41
  %44 = steeroutpred reverse i32 %23, i1 %41
  br i1 %41, label %3, label %45

45:                                               ; preds = %39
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
