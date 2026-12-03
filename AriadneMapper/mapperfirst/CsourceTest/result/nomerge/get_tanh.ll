; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_get_tanh_19253_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\get_tanh.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @get_tanh(ptr noalias %0, ptr noalias %1) #0 {
  %3 = steeroutdata predicted gen i32 0, i32 1
  br label %4

4:                                                ; preds = %27, %2
  %5 = philoopdatapath pred %30, ptr [ %1, %2 ], [ %5, %27 ]
  %6 = philoopdatapath pred %30, ptr [ %0, %2 ], [ %6, %27 ]
  %.011 = philoopdatapath pred %30, i32 [ %3, %2 ], [ %29, %27 ]
  %7 = philooppred i1 %30, i32 1, i32 %28
  %8 = philooppred i1 %30, i32 1, i32 %11
  %9 = sext i32 %.011 to i64
  %10 = getelementptr inbounds i32, ptr %5, i64 %9
  %11 = predload i32 ptr %10, i32 %8
  %12 = sext i32 %11 to i64
  %13 = getelementptr inbounds float, ptr %6, i64 %12
  %14 = predload float ptr %13, i32 %7
  %15 = fpext float %14 to double
  %16 = fcmp ult double %15, 1.0
  %17 = steeroutdata float %14, i1 %16
  %18 = steeroutdata double %15, i1 %16
  br i1 %16, label %19, label %27

19:                                               ; preds = %4
  %20 = fmul float %17, %17
  %21 = fpext float %20 to double
  %22 = fadd double %21, 19.523810000000001
  %23 = fmul double %22, %18
  %t38 = fmul double %23, %18
  %24 = fadd double %t38, 3.7047620000000001
  %25 = fmul double %24, %18
  %26 = fptrunc double %25 to float
  br label %27

27:                                               ; preds = %19, %4
  %.0 = phibranchdatapath pred %16, float [ %26, %19 ], [ 1.0, %4 ]
  %28 = storeout float %.0, ptr %13
  %29 = add nsw i32 %.011, 1
  %30 = icmp slt i32 %29, 1000
  %31 = steeroutpred reverse i32 %11, i1 %30
  %32 = steeroutpred reverse i32 %28, i1 %30
  br i1 %30, label %4, label %33

33:                                               ; preds = %27
  ret i32 0
}

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare double @llvm.fmuladd.f64(double, double, double) #1

attributes #0 = { noinline nounwind uwtable "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="x86-64" "target-features"="+cmov,+cx8,+fxsr,+mmx,+sse,+sse2,+x87" "tune-cpu"="generic" }
attributes #1 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }

!llvm.module.flags = !{!0, !1, !2, !3}
!llvm.ident = !{!4}

!0 = !{i32 1, !"wchar_size", i32 2}
!1 = !{i32 8, !"PIC Level", i32 2}
!2 = !{i32 7, !"uwtable", i32 2}
!3 = !{i32 1, !"MaxTLSAlign", i32 65536}
!4 = !{!"clang version 20.1.4"}
