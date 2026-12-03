; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_spmv_19305_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\spmv.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

; Function Attrs: noinline nounwind uwtable
define dso_local void @spmv(ptr noalias %0, ptr noalias %1, ptr noalias %2, ptr noalias %3, ptr noalias %4) #0 {
  %6 = steeroutdata predicted gen i32 0, i32 1
  br label %7

7:                                                ; preds = %70, %5
  %8 = philoopdatapath pred %73, ptr [ %2, %5 ], [ %8, %70 ]
  %9 = philoopdatapath pred %73, ptr [ %0, %5 ], [ %9, %70 ]
  %10 = philoopdatapath pred %73, ptr [ %1, %5 ], [ %10, %70 ]
  %11 = philoopdatapath pred %73, ptr [ %3, %5 ], [ %11, %70 ]
  %12 = philoopdatapath pred %73, ptr [ %4, %5 ], [ %12, %70 ]
  %.024 = philoopdatapath pred %73, i32 [ %6, %5 ], [ %22, %70 ]
  %13 = philooppred i1 %73, i32 1, i32 %72
  %14 = philooppred i1 %73, i32 1, i32 %43
  %15 = philooppred i1 %73, i32 1, i32 %44
  %16 = philooppred i1 %73, i32 1, i32 %45
  %17 = philooppred i1 %73, i32 1, i32 %25
  %18 = philooppred i1 %73, i32 1, i32 %21
  %19 = sext i32 %.024 to i64
  %20 = getelementptr inbounds i32, ptr %8, i64 %19
  %21 = predload i32 ptr %20, i32 %18
  %22 = add nsw i32 %.024, 1
  %23 = sext i32 %22 to i64
  %24 = getelementptr inbounds i32, ptr %8, i64 %23
  %25 = predload i32 ptr %24, i32 %17
  %26 = icmp slt i32 %21, %25
  %27 = steeroutdata i32 0, i1 %26
  %28 = steeroutdata i32 %21, i1 %26
  %29 = steeroutdata ptr %9, i1 %26
  %30 = steeroutdata ptr %10, i1 %26
  %31 = steeroutdata ptr %11, i1 %26
  %32 = steeroutdata i32 %25, i1 %26
  %33 = steeroutdata predicted gen i32 1, i32 %16
  %34 = orpred reverse i32 %33, i32 0, i1 %26
  %35 = orpred i32 %33, i32 0, i1 %26
  %36 = steeroutdata predicted gen i32 1, i32 %15
  %37 = orpred reverse i32 %36, i32 0, i1 %26
  %38 = orpred i32 %36, i32 0, i1 %26
  %39 = steeroutdata predicted gen i32 1, i32 %14
  %40 = orpred reverse i32 %39, i32 0, i1 %26
  %41 = orpred i32 %39, i32 0, i1 %26
  br i1 %26, label %.lr.ph, label %Flow

.lr.ph:                                           ; preds = %7
  br label %46

Flow:                                             ; preds = %._crit_edge, %7
  %42 = phibranchdatapath pred %26, i32 [ %66, %._crit_edge ], [ 0, %7 ]
  %43 = phibranchpred i1 %26, i32 %69, i32 %40
  %44 = phibranchpred i1 %26, i32 %68, i32 %37
  %45 = phibranchpred i1 %26, i32 %67, i32 %34
  br label %70

46:                                               ; preds = %46, %.lr.ph
  %.03 = philoopdatapath pred %65, i32 [ %27, %.lr.ph ], [ %63, %46 ]
  %47 = philoopdatapath pred %65, ptr [ %29, %.lr.ph ], [ %47, %46 ]
  %48 = philoopdatapath pred %65, ptr [ %30, %.lr.ph ], [ %48, %46 ]
  %49 = philoopdatapath pred %65, ptr [ %31, %.lr.ph ], [ %49, %46 ]
  %50 = philoopdatapath pred %65, i32 [ %32, %.lr.ph ], [ %50, %46 ]
  %.011 = philoopdatapath pred %65, i32 [ %28, %.lr.ph ], [ %64, %46 ]
  %51 = philooppred i1 %65, i32 %41, i32 %61
  %52 = philooppred i1 %65, i32 %38, i32 %58
  %53 = philooppred i1 %65, i32 %35, i32 %56
  %54 = sext i32 %.011 to i64
  %55 = getelementptr inbounds i32, ptr %47, i64 %54
  %56 = predload i32 ptr %55, i32 %53
  %57 = getelementptr inbounds i32, ptr %48, i64 %54
  %58 = predload i32 ptr %57, i32 %52
  %59 = sext i32 %58 to i64
  %60 = getelementptr inbounds i32, ptr %49, i64 %59
  %61 = predload i32 ptr %60, i32 %51
  %62 = mul nsw i32 %56, %61
  %63 = add nsw i32 %.03, %62
  %64 = add nsw i32 %.011, 1
  %65 = icmp slt i32 %64, %50
  %66 = steeroutdata reverse i32 %63, i1 %65
  %67 = steeroutpred reverse i32 %56, i1 %65
  %68 = steeroutpred reverse i32 %58, i1 %65
  %69 = steeroutpred reverse i32 %61, i1 %65
  br i1 %65, label %46, label %._crit_edge

._crit_edge:                                      ; preds = %46
  br label %Flow

70:                                               ; preds = %Flow
  %71 = getelementptr inbounds i32, ptr %12, i64 %19
  %72 = predstore i32 %42, ptr %71, i32 %13
  %73 = icmp slt i32 %22, 50
  %74 = steeroutpred reverse i32 %21, i1 %73
  %75 = steeroutpred reverse i32 %25, i1 %73
  %76 = steeroutpred reverse i32 %45, i1 %73
  %77 = steeroutpred reverse i32 %44, i1 %73
  %78 = steeroutpred reverse i32 %43, i1 %73
  %79 = steeroutpred reverse i32 %72, i1 %73
  br i1 %73, label %7, label %80

80:                                               ; preds = %70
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
