; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_histogram_19259_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\histogram.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @histogram(ptr noalias %0, ptr noalias %1, ptr noalias %2, i32 noundef %3) #0 {
  %5 = icmp slt i32 0, %3
  %6 = steeroutdata i32 0, i1 %5
  %7 = steeroutdata ptr %0, i1 %5
  %8 = steeroutdata ptr %2, i1 %5
  %9 = steeroutdata ptr %1, i1 %5
  %10 = steeroutdata i32 %3, i1 %5
  %11 = steeroutdata predicted gen i32 1, i32 1
  %12 = orpred reverse i32 %11, i32 0, i1 %5
  %13 = orpred i32 %11, i32 0, i1 %5
  %14 = steeroutdata predicted gen i32 1, i32 1
  %15 = orpred reverse i32 %14, i32 0, i1 %5
  %16 = orpred i32 %14, i32 0, i1 %5
  %17 = steeroutdata predicted gen i32 1, i32 1
  %18 = orpred reverse i32 %17, i32 0, i1 %5
  %19 = orpred i32 %17, i32 0, i1 %5
  br i1 %5, label %.lr.ph, label %Flow

.lr.ph:                                           ; preds = %4
  br label %23

Flow:                                             ; preds = %._crit_edge, %4
  %20 = phibranchpred i1 %5, float %45, i32 %18
  %21 = phibranchpred i1 %5, i32 %44, i32 %15
  %22 = phibranchpred i1 %5, i32 %43, i32 %12
  br label %46

23:                                               ; preds = %23, %.lr.ph
  %24 = philoopdatapath pred %42, ptr [ %7, %.lr.ph ], [ %24, %23 ]
  %25 = philoopdatapath pred %42, ptr [ %8, %.lr.ph ], [ %25, %23 ]
  %26 = philoopdatapath pred %42, ptr [ %9, %.lr.ph ], [ %26, %23 ]
  %27 = philoopdatapath pred %42, i32 [ %10, %.lr.ph ], [ %27, %23 ]
  %.01 = philoopdatapath pred %42, i32 [ %6, %.lr.ph ], [ %41, %23 ]
  %28 = philooppred i1 %42, i32 %19, float %38
  %29 = philooppred i1 %42, i32 %16, i32 %40
  %30 = philooppred i1 %42, i32 %13, i32 %33
  %31 = sext i32 %.01 to i64
  %32 = getelementptr inbounds i32, ptr %24, i64 %31
  %33 = predload i32 ptr %32, i32 %30
  %34 = sext i32 %33 to i64
  %35 = getelementptr inbounds float, ptr %25, i64 %34
  %36 = predload float ptr %35, i32 %29
  %37 = getelementptr inbounds float, ptr %26, i64 %31
  %38 = predload float ptr %37, i32 %28
  %39 = fadd float %36, %38
  %40 = predstore float %39, ptr %35, float %36
  %41 = add nsw i32 %.01, 1
  %42 = icmp slt i32 %41, %27
  %43 = steeroutpred reverse i32 %33, i1 %42
  %44 = steeroutpred reverse i32 %40, i1 %42
  %45 = steeroutpred reverse float %38, i1 %42
  br i1 %42, label %23, label %._crit_edge

._crit_edge:                                      ; preds = %23
  br label %Flow

46:                                               ; preds = %Flow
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
