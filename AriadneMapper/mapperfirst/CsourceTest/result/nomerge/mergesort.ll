; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_mergesort_19289_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\mergesort.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @mergesort(ptr noalias %0, ptr noalias %1, i32 noundef %2) #0 {
  %4 = icmp slt i32 1, %2
  %5 = steeroutdata i32 1, i1 %4
  %6 = steeroutdata i32 %2, i1 %4
  %7 = steeroutdata ptr %0, i1 %4
  %8 = steeroutdata ptr %1, i1 %4
  %9 = steeroutdata predicted gen i32 1, i32 1
  %10 = orpred reverse i32 %9, i32 0, i1 %4
  %11 = orpred i32 %9, i32 0, i1 %4
  %12 = steeroutdata predicted gen i32 1, i32 1
  %13 = orpred reverse i32 %12, i32 0, i1 %4
  %14 = orpred i32 %12, i32 0, i1 %4
  br i1 %4, label %.preheader1.lr.ph, label %Flow6

.preheader1.lr.ph:                                ; preds = %3
  br label %.preheader1

Flow6:                                            ; preds = %._crit_edge15, %3
  %15 = phibranchpred i1 %4, i32 %191, i32 %13
  %16 = phibranchpred i1 %4, i32 %190, i32 %10
  br label %192

.preheader1:                                      ; preds = %188, %.preheader1.lr.ph
  %17 = philoopdatapath pred %189, i32 [ %6, %.preheader1.lr.ph ], [ %17, %188 ]
  %18 = philoopdatapath pred %189, ptr [ %7, %.preheader1.lr.ph ], [ %18, %188 ]
  %19 = philoopdatapath pred %189, ptr [ %8, %.preheader1.lr.ph ], [ %19, %188 ]
  %.0414 = philoopdatapath pred %189, i32 [ %5, %.preheader1.lr.ph ], [ %40, %188 ]
  %20 = philooppred i1 %189, i32 %14, i32 %41
  %21 = philooppred i1 %189, i32 %11, i32 %42
  %22 = icmp sge i32 0, %17
  %23 = steeroutdata i32 %.0414, i1 %22
  %24 = steeroutdata reverse i1 true, i1 %22
  br i1 %22, label %.preheader1._crit_edge, label %Flow4

.preheader1._crit_edge:                           ; preds = %.preheader1
  %.pre = mul nsw i32 2, %23
  br label %Flow4

Flow4:                                            ; preds = %.preheader1._crit_edge, %.preheader1
  %25 = phibranchdatapath pred %22, i32 [ %.pre, %.preheader1._crit_edge ], [ undef, %.preheader1 ]
  %26 = phibranchdatapath pred %22, i1 [ false, %.preheader1._crit_edge ], [ %24, %.preheader1 ]
  %27 = icmp eq i1 true, %26
  %28 = steeroutdata i32 0, i1 %27
  %29 = steeroutdata i32 %.0414, i1 %27
  %30 = steeroutdata i32 %17, i1 %27
  %31 = steeroutdata ptr %18, i1 %27
  %32 = steeroutdata ptr %19, i1 %27
  %33 = steeroutdata reverse i32 %25, i1 %27
  %34 = steeroutdata predicted gen i32 1, i32 %21
  %35 = orpred reverse i32 %34, i32 0, i1 %27
  %36 = orpred i32 %34, i32 0, i1 %27
  %37 = steeroutdata predicted gen i32 1, i32 %20
  %38 = orpred reverse i32 %37, i32 0, i1 %27
  %39 = orpred i32 %37, i32 0, i1 %27
  br i1 %27, label %.lr.ph12, label %Flow5

.lr.ph12:                                         ; preds = %Flow4
  br label %43

Flow5:                                            ; preds = %._crit_edge13, %Flow4
  %40 = phibranchdatapath pred %27, i32 [ %185, %._crit_edge13 ], [ %33, %Flow4 ]
  %41 = phibranchpred i1 %27, i32 %187, i32 %38
  %42 = phibranchpred i1 %27, i32 %186, i32 %35
  br label %188

43:                                               ; preds = %183, %.lr.ph12
  %44 = philoopdatapath pred %184, i32 [ %29, %.lr.ph12 ], [ %44, %183 ]
  %45 = philoopdatapath pred %184, i32 [ %30, %.lr.ph12 ], [ %45, %183 ]
  %46 = philoopdatapath pred %184, ptr [ %31, %.lr.ph12 ], [ %46, %183 ]
  %47 = philoopdatapath pred %184, ptr [ %32, %.lr.ph12 ], [ %47, %183 ]
  %.0311 = philoopdatapath pred %184, i32 [ %28, %.lr.ph12 ], [ %53, %183 ]
  %48 = philooppred i1 %184, i32 %39, i32 %128
  %49 = philooppred i1 %184, i32 %36, i32 %129
  %50 = add nsw i32 %.0311, %44
  %51 = sub nsw i32 %50, 1
  %52 = mul nsw i32 2, %44
  %53 = add nsw i32 %.0311, %52
  %54 = sub nsw i32 %53, 1
  %55 = icmp slt i32 %54, %45
  %. = select i1 %55, i32 %54, i32 %45
  %56 = icmp sle i32 %.0311, %51
  %57 = steeroutdata i32 %.0311, i1 %56
  %58 = steeroutdata ptr %46, i1 %56
  %59 = steeroutdata ptr %47, i1 %56
  %60 = steeroutdata i32 %51, i1 %56
  %61 = steeroutdata predicted gen i32 1, i32 %49
  %62 = orpred reverse i32 %61, i32 0, i1 %56
  %63 = orpred i32 %61, i32 0, i1 %56
  %64 = steeroutdata predicted gen i32 1, i32 %48
  %65 = orpred reverse i32 %64, i32 0, i1 %56
  %66 = orpred i32 %64, i32 0, i1 %56
  br i1 %56, label %.lr.ph, label %Flow3

.lr.ph:                                           ; preds = %43
  br label %69

Flow3:                                            ; preds = %._crit_edge, %43
  %67 = phibranchpred i1 %56, i32 %83, i32 %65
  %68 = phibranchpred i1 %56, i32 %82, i32 %62
  br label %84

69:                                               ; preds = %69, %.lr.ph
  %70 = philoopdatapath pred %81, ptr [ %58, %.lr.ph ], [ %70, %69 ]
  %71 = philoopdatapath pred %81, ptr [ %59, %.lr.ph ], [ %71, %69 ]
  %72 = philoopdatapath pred %81, i32 [ %60, %.lr.ph ], [ %72, %69 ]
  %.051 = philoopdatapath pred %81, i32 [ %57, %.lr.ph ], [ %80, %69 ]
  %73 = philooppred i1 %81, i32 %66, i32 %79
  %74 = philooppred i1 %81, i32 %63, i32 %77
  %75 = sext i32 %.051 to i64
  %76 = getelementptr inbounds i32, ptr %70, i64 %75
  %77 = predload i32 ptr %76, i32 %74
  %78 = getelementptr inbounds i32, ptr %71, i64 %75
  %79 = predstore i32 %77, ptr %78, i32 %73
  %80 = add nsw i32 %.051, 1
  %81 = icmp sle i32 %80, %72
  %82 = steeroutpred reverse i32 %77, i1 %81
  %83 = steeroutpred reverse i32 %79, i1 %81
  br i1 %81, label %69, label %._crit_edge

._crit_edge:                                      ; preds = %69
  br label %Flow3

84:                                               ; preds = %Flow3
  %85 = icmp sle i32 %50, %.
  %86 = steeroutdata i32 %50, i1 %85
  %87 = steeroutdata ptr %46, i1 %85
  %88 = steeroutdata i32 %., i1 %85
  %89 = steeroutdata ptr %47, i1 %85
  %90 = steeroutdata predicted gen i32 1, i32 %68
  %91 = orpred reverse i32 %90, i32 0, i1 %85
  %92 = orpred i32 %90, i32 0, i1 %85
  %93 = steeroutdata predicted gen i32 1, i32 %67
  %94 = orpred reverse i32 %93, i32 0, i1 %85
  %95 = orpred i32 %93, i32 0, i1 %85
  br i1 %85, label %.lr.ph4, label %Flow2

.lr.ph4:                                          ; preds = %84
  br label %109

..preheader_crit_edge:                            ; preds = %109
  br label %Flow2

.preheader:                                       ; preds = %Flow2
  %96 = icmp sle i32 %.0311, %.
  %97 = steeroutdata i32 %.0311, i1 %96
  %98 = steeroutdata i32 %., i1 %96
  %99 = steeroutdata ptr %47, i1 %96
  %100 = steeroutdata ptr %46, i1 %96
  %101 = steeroutdata predicted gen i32 1, i32 %108
  %102 = orpred reverse i32 %101, i32 0, i1 %96
  %103 = orpred i32 %101, i32 0, i1 %96
  %104 = steeroutdata predicted gen i32 1, i32 %107
  %105 = orpred reverse i32 %104, i32 0, i1 %96
  %106 = orpred i32 %104, i32 0, i1 %96
  br i1 %96, label %.lr.ph9, label %Flow1

.lr.ph9:                                          ; preds = %.preheader
  br label %130

Flow2:                                            ; preds = %..preheader_crit_edge, %84
  %107 = phibranchpred i1 %85, i32 %127, i32 %94
  %108 = phibranchpred i1 %85, i32 %126, i32 %91
  br label %.preheader

109:                                              ; preds = %109, %.lr.ph4
  %110 = philoopdatapath pred %125, ptr [ %87, %.lr.ph4 ], [ %110, %109 ]
  %111 = philoopdatapath pred %125, i32 [ %86, %.lr.ph4 ], [ %111, %109 ]
  %112 = philoopdatapath pred %125, i32 [ %88, %.lr.ph4 ], [ %112, %109 ]
  %113 = philoopdatapath pred %125, ptr [ %89, %.lr.ph4 ], [ %113, %109 ]
  %.022 = philoopdatapath pred %125, i32 [ %86, %.lr.ph4 ], [ %124, %109 ]
  %114 = philooppred i1 %125, i32 %95, i32 %123
  %115 = philooppred i1 %125, i32 %92, i32 %118
  %116 = sext i32 %.022 to i64
  %117 = getelementptr inbounds i32, ptr %110, i64 %116
  %118 = predload i32 ptr %117, i32 %115
  %119 = add nsw i32 %111, %112
  %120 = sub nsw i32 %119, %.022
  %121 = sext i32 %120 to i64
  %122 = getelementptr inbounds i32, ptr %113, i64 %121
  %123 = predstore i32 %118, ptr %122, i32 %114
  %124 = add nsw i32 %.022, 1
  %125 = icmp sle i32 %124, %112
  %126 = steeroutpred reverse i32 %118, i1 %125
  %127 = steeroutpred reverse i32 %123, i1 %125
  br i1 %125, label %109, label %..preheader_crit_edge

Flow1:                                            ; preds = %._crit_edge10, %.preheader
  %128 = phibranchpred i1 %96, i32 %182, i32 %105
  %129 = phibranchpred i1 %96, i32 %181, i32 %102
  br label %183

130:                                              ; preds = %177, %.lr.ph9
  %.018 = philoopdatapath pred %180, i32 [ %97, %.lr.ph9 ], [ %179, %177 ]
  %.17 = philoopdatapath pred %180, i32 [ %98, %.lr.ph9 ], [ %.2, %177 ]
  %131 = philoopdatapath pred %180, ptr [ %99, %.lr.ph9 ], [ %131, %177 ]
  %132 = philoopdatapath pred %180, ptr [ %100, %.lr.ph9 ], [ %132, %177 ]
  %133 = philoopdatapath pred %180, i32 [ %98, %.lr.ph9 ], [ %133, %177 ]
  %.165 = philoopdatapath pred %180, i32 [ %97, %.lr.ph9 ], [ %.27, %177 ]
  %134 = philooppred i1 %180, i32 %106, i32 %141
  %135 = philooppred i1 %180, i32 %103, i32 %178
  %136 = sext i32 %.17 to i64
  %137 = getelementptr inbounds i32, ptr %131, i64 %136
  %138 = predload i32 ptr %137, i32 %134
  %139 = sext i32 %.165 to i64
  %140 = getelementptr inbounds i32, ptr %131, i64 %139
  %141 = predload i32 ptr %140, i32 %138
  %142 = icmp sge i32 %138, %141
  %143 = steeroutdata i32 %.018, i1 %142
  %144 = steeroutdata ptr %132, i1 %142
  %145 = steeroutdata i32 %141, i1 %142
  %146 = steeroutdata i32 %.165, i1 %142
  %147 = steeroutdata i32 %.17, i1 %142
  %148 = steeroutdata reverse i1 true, i1 %142
  %149 = steeroutdata predicted gen i32 1, i32 %135
  %150 = orpred reverse i32 %149, i32 0, i1 %142
  %151 = orpred i32 %149, i32 0, i1 %142
  br i1 %142, label %172, label %Flow

Flow:                                             ; preds = %172, %130
  %152 = phibranchdatapath pred %142, i32 [ %147, %172 ], [ undef, %130 ]
  %153 = phibranchdatapath pred %142, i32 [ %176, %172 ], [ undef, %130 ]
  %154 = phibranchdatapath pred %142, i1 [ false, %172 ], [ %148, %130 ]
  %155 = phibranchpred i1 %142, i32 %175, i32 %150
  %156 = icmp eq i1 true, %154
  %157 = steeroutdata i32 %.018, i1 %156
  %158 = steeroutdata ptr %132, i1 %156
  %159 = steeroutdata i32 %138, i1 %156
  %160 = steeroutdata i32 %.17, i1 %156
  %161 = steeroutdata i32 %.165, i1 %156
  %162 = steeroutdata reverse i32 %153, i1 %156
  %163 = steeroutdata reverse i32 %152, i1 %156
  %164 = steeroutdata predicted gen i32 1, i32 %155
  %165 = orpred reverse i32 %164, i32 0, i1 %156
  %166 = orpred i32 %164, i32 0, i1 %156
  br i1 %156, label %167, label %177

167:                                              ; preds = %Flow
  %168 = sext i32 %157 to i64
  %169 = getelementptr inbounds i32, ptr %158, i64 %168
  %170 = predstore i32 %159, ptr %169, i32 %166
  %171 = sub nsw i32 %160, 1
  br label %177

172:                                              ; preds = %130
  %173 = sext i32 %143 to i64
  %174 = getelementptr inbounds i32, ptr %144, i64 %173
  %175 = predstore i32 %145, ptr %174, i32 %151
  %176 = add nsw i32 %146, 1
  br label %Flow

177:                                              ; preds = %167, %Flow
  %.27 = phibranchdatapath pred %156, i32 [ %161, %167 ], [ %162, %Flow ]
  %.2 = phibranchdatapath pred %156, i32 [ %171, %167 ], [ %163, %Flow ]
  %178 = phibranchpred i1 %156, i32 %170, i32 %165
  %179 = add nsw i32 %.018, 1
  %180 = icmp sle i32 %179, %133
  %181 = steeroutpred reverse i32 %178, i1 %180
  %182 = steeroutpred reverse i32 %141, i1 %180
  br i1 %180, label %130, label %._crit_edge10

._crit_edge10:                                    ; preds = %177
  br label %Flow1

183:                                              ; preds = %Flow1
  %184 = icmp slt i32 %53, %45
  %185 = steeroutdata reverse i32 %52, i1 %184
  %186 = steeroutpred reverse i32 %129, i1 %184
  %187 = steeroutpred reverse i32 %128, i1 %184
  br i1 %184, label %43, label %._crit_edge13

._crit_edge13:                                    ; preds = %183
  br label %Flow5

188:                                              ; preds = %Flow5
  %189 = icmp slt i32 %40, %17
  %190 = steeroutpred reverse i32 %42, i1 %189
  %191 = steeroutpred reverse i32 %41, i1 %189
  br i1 %189, label %.preheader1, label %._crit_edge15

._crit_edge15:                                    ; preds = %188
  br label %Flow6

192:                                              ; preds = %Flow6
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
