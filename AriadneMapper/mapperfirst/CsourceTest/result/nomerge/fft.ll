; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_fft_19240_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\fft.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @fft(ptr noalias %0, ptr noalias %1, ptr noalias %2, ptr noalias %3, i32 noundef %4) #0 {
  %6 = ashr i32 %4, 1
  %7 = icmp ne i32 %6, 0
  %8 = steeroutdata i32 0, i1 %7
  %9 = steeroutdata i32 %6, i1 %7
  %10 = steeroutdata i32 %4, i1 %7
  %11 = steeroutdata ptr %0, i1 %7
  %12 = steeroutdata ptr %1, i1 %7
  %13 = steeroutdata ptr %2, i1 %7
  %14 = steeroutdata ptr %3, i1 %7
  %15 = steeroutdata predicted gen i32 1, i32 1
  %16 = orpred reverse i32 %15, i32 0, i1 %7
  %17 = orpred i32 %15, i32 0, i1 %7
  %18 = steeroutdata predicted gen i32 1, i32 1
  %19 = orpred reverse i32 %18, i32 0, i1 %7
  %20 = orpred i32 %18, i32 0, i1 %7
  %21 = steeroutdata predicted gen i32 1, i32 1
  %22 = orpred reverse i32 %21, i32 0, i1 %7
  %23 = orpred i32 %21, i32 0, i1 %7
  %24 = steeroutdata predicted gen i32 1, i32 1
  %25 = orpred reverse i32 %24, i32 0, i1 %7
  %26 = orpred i32 %24, i32 0, i1 %7
  %27 = steeroutdata predicted gen i32 1, i32 1
  %28 = orpred reverse i32 %27, i32 0, i1 %7
  %29 = orpred i32 %27, i32 0, i1 %7
  %30 = steeroutdata predicted gen i32 1, i32 1
  %31 = orpred reverse i32 %30, i32 0, i1 %7
  %32 = orpred i32 %30, i32 0, i1 %7
  br i1 %7, label %.preheader.lr.ph, label %Flow1

.preheader.lr.ph:                                 ; preds = %5
  br label %.preheader

Flow1:                                            ; preds = %._crit_edge5, %5
  %33 = phibranchpred i1 %7, double %176, i32 %31
  %34 = phibranchpred i1 %7, double %175, i32 %28
  %35 = phibranchpred i1 %7, i32 %174, i32 %25
  %36 = phibranchpred i1 %7, i32 %173, i32 %22
  %37 = phibranchpred i1 %7, i32 %172, i32 %19
  %38 = phibranchpred i1 %7, i32 %171, i32 %16
  br label %177

.preheader:                                       ; preds = %168, %.preheader.lr.ph
  %.04 = philoopdatapath pred %170, i32 [ %8, %.preheader.lr.ph ], [ %77, %168 ]
  %39 = philoopdatapath pred %170, i32 [ %10, %.preheader.lr.ph ], [ %39, %168 ]
  %40 = philoopdatapath pred %170, ptr [ %11, %.preheader.lr.ph ], [ %40, %168 ]
  %41 = philoopdatapath pred %170, ptr [ %12, %.preheader.lr.ph ], [ %41, %168 ]
  %42 = philoopdatapath pred %170, ptr [ %13, %.preheader.lr.ph ], [ %42, %168 ]
  %43 = philoopdatapath pred %170, ptr [ %14, %.preheader.lr.ph ], [ %43, %168 ]
  %.013 = philoopdatapath pred %170, i32 [ %9, %.preheader.lr.ph ], [ %169, %168 ]
  %44 = philooppred i1 %170, i32 %32, double %78
  %45 = philooppred i1 %170, i32 %29, double %79
  %46 = philooppred i1 %170, i32 %26, i32 %80
  %47 = philooppred i1 %170, i32 %23, i32 %81
  %48 = philooppred i1 %170, i32 %20, i32 %82
  %49 = philooppred i1 %170, i32 %17, i32 %83
  %50 = icmp slt i32 %.013, %39
  %51 = steeroutdata i32 %.04, i1 %50
  %52 = steeroutdata i32 %.013, i1 %50
  %53 = steeroutdata ptr %40, i1 %50
  %54 = steeroutdata ptr %41, i1 %50
  %55 = steeroutdata i32 %39, i1 %50
  %56 = steeroutdata ptr %42, i1 %50
  %57 = steeroutdata ptr %43, i1 %50
  %58 = steeroutdata reverse i32 %.04, i1 %50
  %59 = steeroutdata predicted gen i32 1, i32 %49
  %60 = orpred reverse i32 %59, i32 0, i1 %50
  %61 = orpred i32 %59, i32 0, i1 %50
  %62 = steeroutdata predicted gen i32 1, i32 %48
  %63 = orpred reverse i32 %62, i32 0, i1 %50
  %64 = orpred i32 %62, i32 0, i1 %50
  %65 = steeroutdata predicted gen i32 1, i32 %47
  %66 = orpred reverse i32 %65, i32 0, i1 %50
  %67 = orpred i32 %65, i32 0, i1 %50
  %68 = steeroutdata predicted gen i32 1, i32 %46
  %69 = orpred reverse i32 %68, i32 0, i1 %50
  %70 = orpred i32 %68, i32 0, i1 %50
  %71 = steeroutdata predicted gen i32 1, i32 %45
  %72 = orpred reverse i32 %71, i32 0, i1 %50
  %73 = orpred i32 %71, i32 0, i1 %50
  %74 = steeroutdata predicted gen i32 1, i32 %44
  %75 = orpred reverse i32 %74, i32 0, i1 %50
  %76 = orpred i32 %74, i32 0, i1 %50
  br i1 %50, label %.lr.ph, label %Flow

.lr.ph:                                           ; preds = %.preheader
  br label %84

Flow:                                             ; preds = %._crit_edge, %.preheader
  %77 = phibranchdatapath pred %50, i32 [ %161, %._crit_edge ], [ %58, %.preheader ]
  %78 = phibranchpred i1 %50, double %167, i32 %75
  %79 = phibranchpred i1 %50, double %166, i32 %72
  %80 = phibranchpred i1 %50, i32 %165, i32 %69
  %81 = phibranchpred i1 %50, i32 %164, i32 %66
  %82 = phibranchpred i1 %50, i32 %163, i32 %63
  %83 = phibranchpred i1 %50, i32 %162, i32 %60
  br label %168

84:                                               ; preds = %153, %.lr.ph
  %.12 = philoopdatapath pred %160, i32 [ %51, %.lr.ph ], [ %158, %153 ]
  %85 = philoopdatapath pred %160, i32 [ %52, %.lr.ph ], [ %85, %153 ]
  %86 = philoopdatapath pred %160, ptr [ %53, %.lr.ph ], [ %86, %153 ]
  %87 = philoopdatapath pred %160, ptr [ %54, %.lr.ph ], [ %87, %153 ]
  %88 = philoopdatapath pred %160, i32 [ %55, %.lr.ph ], [ %88, %153 ]
  %89 = philoopdatapath pred %160, ptr [ %56, %.lr.ph ], [ %89, %153 ]
  %90 = philoopdatapath pred %160, ptr [ %57, %.lr.ph ], [ %90, %153 ]
  %.021 = philoopdatapath pred %160, i32 [ %52, %.lr.ph ], [ %159, %153 ]
  %91 = philooppred i1 %160, i32 %76, double %154
  %92 = philooppred i1 %160, i32 %73, double %155
  %93 = philooppred i1 %160, i32 %70, i32 %156
  %94 = philooppred i1 %160, i32 %67, i32 %116
  %95 = philooppred i1 %160, i32 %64, i32 %157
  %96 = philooppred i1 %160, i32 %61, i32 %108
  %97 = or i32 %.021, %85
  %98 = xor i32 %97, %85
  %99 = sext i32 %98 to i64
  %100 = getelementptr inbounds double, ptr %86, i64 %99
  %101 = predload double ptr %100, i32 %96
  %102 = sext i32 %97 to i64
  %103 = getelementptr inbounds double, ptr %86, i64 %102
  %104 = predload double ptr %103, i32 %95
  %105 = fadd double %101, %104
  %106 = fsub double %101, %104
  %107 = predstore double %106, ptr %103, double %104
  %108 = predstore double %105, ptr %100, double %101
  %109 = getelementptr inbounds double, ptr %87, i64 %99
  %110 = predload double ptr %109, i32 %94
  %111 = getelementptr inbounds double, ptr %87, i64 %102
  %112 = predload double ptr %111, i32 %93
  %113 = fadd double %110, %112
  %114 = fsub double %110, %112
  %115 = predstore double %114, ptr %111, double %112
  %116 = predstore double %113, ptr %109, double %110
  %117 = shl i32 %98, %.12
  %118 = sub nsw i32 %88, 1
  %119 = and i32 %117, %118
  %120 = icmp ne i32 %119, 0
  %121 = steeroutdata i32 %119, i1 %120
  %122 = steeroutdata ptr %89, i1 %120
  %123 = steeroutdata ptr %103, i1 %120
  %124 = steeroutdata ptr %90, i1 %120
  %125 = steeroutdata double %114, i1 %120
  %126 = steeroutdata ptr %111, i1 %120
  %127 = steeroutdata predicted gen i32 1, i32 %107
  %128 = orpred i32 %127, i32 0, i1 %120
  %129 = orpred reverse i32 %127, i32 0, i1 %120
  %130 = steeroutdata predicted gen i32 1, i32 %115
  %131 = orpred i32 %130, i32 0, i1 %120
  %132 = orpred reverse i32 %130, i32 0, i1 %120
  %133 = steeroutdata predicted gen i32 1, i32 %92
  %134 = orpred reverse i32 %133, i32 0, i1 %120
  %135 = orpred i32 %133, i32 0, i1 %120
  %136 = steeroutdata predicted gen i32 1, i32 %91
  %137 = orpred reverse i32 %136, i32 0, i1 %120
  %138 = orpred i32 %136, i32 0, i1 %120
  br i1 %120, label %139, label %153

139:                                              ; preds = %84
  %140 = sext i32 %121 to i64
  %141 = getelementptr inbounds double, ptr %122, i64 %140
  %142 = predload double ptr %141, i32 %135
  %143 = predload double ptr %123, i32 %128
  %144 = getelementptr inbounds double, ptr %124, i64 %140
  %145 = predload double ptr %144, i32 %138
  %146 = fmul double %145, %125
  %147 = fneg double %146
  %t129 = fmul double %142, %143
  %148 = fadd double %t129, %147
  %149 = fmul double %145, %143
  %t151 = fmul double %142, %125
  %150 = fadd double %t151, %149
  %151 = predstore double %150, ptr %126, i32 %131
  %152 = predstore double %148, ptr %123, double %143
  br label %153

153:                                              ; preds = %139, %84
  %154 = phibranchpred i1 %120, double %145, i32 %137
  %155 = phibranchpred i1 %120, double %142, i32 %134
  %156 = phibranchpred i1 %120, i32 %151, i32 %132
  %157 = phibranchpred i1 %120, i32 %152, i32 %129
  %158 = add nsw i32 %.12, 1
  %159 = add nsw i32 %97, 1
  %160 = icmp slt i32 %159, %88
  %161 = steeroutdata reverse i32 %158, i1 %160
  %162 = steeroutpred reverse i32 %108, i1 %160
  %163 = steeroutpred reverse i32 %157, i1 %160
  %164 = steeroutpred reverse i32 %116, i1 %160
  %165 = steeroutpred reverse i32 %156, i1 %160
  %166 = steeroutpred reverse double %155, i1 %160
  %167 = steeroutpred reverse double %154, i1 %160
  br i1 %160, label %84, label %._crit_edge

._crit_edge:                                      ; preds = %153
  br label %Flow

168:                                              ; preds = %Flow
  %169 = ashr i32 %.013, 1
  %170 = icmp ne i32 %169, 0
  %171 = steeroutpred reverse i32 %83, i1 %170
  %172 = steeroutpred reverse i32 %82, i1 %170
  %173 = steeroutpred reverse i32 %81, i1 %170
  %174 = steeroutpred reverse i32 %80, i1 %170
  %175 = steeroutpred reverse double %79, i1 %170
  %176 = steeroutpred reverse double %78, i1 %170
  br i1 %170, label %.preheader, label %._crit_edge5

._crit_edge5:                                     ; preds = %168
  br label %Flow1

177:                                              ; preds = %Flow1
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
