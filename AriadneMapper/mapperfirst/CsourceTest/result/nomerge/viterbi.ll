; ModuleID = 'E:\BaiduNetdiskDownload\WriteCompilerSim_final\AriadneToolChainV2\AriadneMapper\mapperfirst\CsourceTest\result\nomerge\temp_viterbi_19318_9.ll'
source_filename = "E:\\BaiduNetdiskDownload\\WriteCompilerSim_final\\AriadneToolChainV2\\AriadneMapper\\mapperfirst\\CsourceTest\\viterbi.c"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-msvc19.39.33523"

@llike = dso_local global [6 x [3 x i32]] zeroinitializer, align 16

; Function Attrs: noinline nounwind uwtable
define dso_local i32 @viterbi(ptr noalias %0, ptr noalias %1, ptr noalias %2, ptr noalias %3, ptr noalias %4) #0 {
  %6 = steeroutdata predicted gen i32 0, i32 1
  %7 = steeroutdata predicted gen i32 1, i32 1
  %8 = steeroutdata predicted gen i32 1, i32 1
  %9 = steeroutdata predicted gen i32 0, i32 1
  %10 = steeroutdata predicted gen i32 4, i32 1
  br label %11

.preheader1:                                      ; preds = %11
  br label %.preheader

11:                                               ; preds = %11, %5
  %12 = philoopdatapath pred %32, ptr [ %1, %5 ], [ %12, %11 ]
  %13 = philoopdatapath pred %32, ptr [ %0, %5 ], [ %13, %11 ]
  %14 = philoopdatapath pred %32, ptr [ %3, %5 ], [ %14, %11 ]
  %.02 = philoopdatapath pred %32, i32 [ %6, %5 ], [ %31, %11 ]
  %15 = philooppred i1 %32, i32 1, i32 %30
  %16 = philooppred i1 %32, i32 1, i32 %27
  %17 = philooppred i1 %32, i32 1, i32 %23
  %18 = philooppred i1 %32, i32 1, i32 %21
  %19 = sext i32 %.02 to i64
  %20 = getelementptr inbounds i32, ptr %12, i64 %19
  %21 = predload i32 ptr %20, i32 %18
  %22 = mul nsw i32 %.02, 3
  %23 = predload i32 ptr %13, i32 %17
  %24 = add nsw i32 %22, %23
  %25 = sext i32 %24 to i64
  %26 = getelementptr inbounds i32, ptr %14, i64 %25
  %27 = predload i32 ptr %26, i32 %16
  %28 = add nsw i32 %21, %27
  %29 = getelementptr inbounds [3 x i32], ptr @llike, i64 0, i64 %19
  %30 = predstore i32 %28, ptr %29, i32 %15
  %31 = add nsw i32 %.02, 1
  %32 = icmp slt i32 %31, 3
  %33 = steeroutpred reverse i32 %21, i1 %32
  %34 = steeroutpred reverse i32 %23, i1 %32
  %35 = steeroutpred reverse i32 %27, i1 %32
  %36 = steeroutpred reverse i32 %30, i1 %32
  br i1 %32, label %11, label %.preheader1

.preheader:                                       ; preds = %105, %.preheader1
  %37 = philoopdatapath pred %107, ptr [ %2, %.preheader1 ], [ %37, %105 ]
  %38 = philoopdatapath pred %107, ptr [ %0, %.preheader1 ], [ %38, %105 ]
  %39 = philoopdatapath pred %107, ptr [ %3, %.preheader1 ], [ %39, %105 ]
  %.096 = philoopdatapath pred %107, i32 [ %7, %.preheader1 ], [ %106, %105 ]
  %40 = philooppred i1 %107, i32 1, i32 %104
  %41 = philooppred i1 %107, i32 1, i32 %103
  %42 = philooppred i1 %107, i32 %36, i32 %102
  %43 = philooppred i1 %107, i32 %35, i32 %101
  %44 = steeroutdata predicted gen i32 0, i32 %.096
  br label %45

45:                                               ; preds = %95, %.preheader
  %46 = philoopdatapath pred %100, i32 [ %.096, %.preheader ], [ %46, %95 ]
  %47 = philoopdatapath pred %100, ptr [ %37, %.preheader ], [ %47, %95 ]
  %48 = philoopdatapath pred %100, ptr [ %38, %.preheader ], [ %48, %95 ]
  %49 = philoopdatapath pred %100, ptr [ %39, %.preheader ], [ %49, %95 ]
  %.085 = philoopdatapath pred %100, i32 [ %44, %.preheader ], [ %99, %95 ]
  %50 = philooppred i1 %100, i32 %40, i32 %94
  %51 = philooppred i1 %100, i32 %41, i32 %66
  %52 = philooppred i1 %100, i32 %42, i32 %98
  %53 = philooppred i1 %100, i32 %43, i32 %70
  %54 = steeroutdata predicted gen i32 1, i32 %.085
  %55 = sub nsw i32 %46, 1
  %56 = sext i32 %55 to i64
  %57 = getelementptr inbounds [6 x [3 x i32]], ptr @llike, i64 0, i64 %56
  %58 = predload i32 ptr %57, i32 %52
  %59 = sext i32 %.085 to i64
  %60 = getelementptr inbounds i32, ptr %47, i64 %59
  %61 = predload i32 ptr %60, i32 %50
  %62 = add nsw i32 %58, %61
  %63 = mul nsw i32 %.085, 3
  %64 = sext i32 %46 to i64
  %65 = getelementptr inbounds i32, ptr %48, i64 %64
  %66 = predload i32 ptr %65, i32 %51
  %67 = add nsw i32 %63, %66
  %68 = sext i32 %67 to i64
  %69 = getelementptr inbounds i32, ptr %49, i64 %68
  %70 = predload i32 ptr %69, i32 %53
  %71 = add nsw i32 %62, %70
  br label %72

72:                                               ; preds = %72, %45
  %.044 = philoopdatapath pred %91, i32 [ %71, %45 ], [ %spec.select, %72 ]
  %73 = philoopdatapath pred %91, ptr [ %57, %45 ], [ %73, %72 ]
  %74 = philoopdatapath pred %91, i32 [ %.085, %45 ], [ %74, %72 ]
  %75 = philoopdatapath pred %91, ptr [ %47, %45 ], [ %75, %72 ]
  %76 = philoopdatapath pred %91, i32 [ %70, %45 ], [ %76, %72 ]
  %.0113 = philoopdatapath pred %91, i32 [ %54, %45 ], [ %90, %72 ]
  %77 = philooppred i1 %91, i32 %61, i32 %86
  %78 = philooppred i1 %91, i32 %58, i32 %81
  %79 = sext i32 %.0113 to i64
  %80 = getelementptr inbounds [3 x i32], ptr %73, i64 0, i64 %79
  %81 = predload i32 ptr %80, i32 %78
  %82 = mul nsw i32 %.0113, 3
  %83 = add nsw i32 %82, %74
  %84 = sext i32 %83 to i64
  %85 = getelementptr inbounds i32, ptr %75, i64 %84
  %86 = predload i32 ptr %85, i32 %77
  %87 = add nsw i32 %81, %86
  %88 = add nsw i32 %87, %76
  %89 = icmp slt i32 %88, %.044
  %spec.select = select i1 %89, i32 %88, i32 %.044
  %90 = add nsw i32 %.0113, 1
  %91 = icmp slt i32 %90, 3
  %92 = steeroutdata reverse i32 %spec.select, i1 %91
  %93 = steeroutpred reverse i32 %81, i1 %91
  %94 = steeroutpred reverse i32 %86, i1 %91
  br i1 %91, label %72, label %95

95:                                               ; preds = %72
  %96 = getelementptr inbounds [6 x [3 x i32]], ptr @llike, i64 0, i64 %64
  %97 = getelementptr inbounds [3 x i32], ptr %96, i64 0, i64 %59
  %98 = predstore i32 %92, ptr %97, i32 %93
  %99 = add nsw i32 %.085, 1
  %100 = icmp slt i32 %99, 3
  %101 = steeroutpred reverse i32 %70, i1 %100
  %102 = steeroutpred reverse i32 %98, i1 %100
  %103 = steeroutpred reverse i32 %66, i1 %100
  %104 = steeroutpred reverse i32 %94, i1 %100
  br i1 %100, label %45, label %105

105:                                              ; preds = %95
  %106 = add nsw i32 %.096, 1
  %107 = icmp slt i32 %106, 6
  %108 = steeroutpred reverse i32 %101, i1 %107
  %109 = steeroutpred reverse i32 %102, i1 %107
  %110 = steeroutpred reverse i32 %103, i1 %107
  %111 = steeroutpred reverse i32 %104, i1 %107
  br i1 %107, label %.preheader, label %112

112:                                              ; preds = %105
  %113 = getelementptr inbounds [6 x [3 x i32]], ptr @llike, i64 0, i64 5
  %114 = predload i32 ptr %113, i32 %109
  br label %115

115:                                              ; preds = %115, %112
  %.19 = philoopdatapath pred %123, i32 [ %8, %112 ], [ %122, %115 ]
  %.018 = philoopdatapath pred %123, i32 [ %9, %112 ], [ %spec.select2, %115 ]
  %.267 = philoopdatapath pred %123, i32 [ %114, %112 ], [ %spec.select1, %115 ]
  %116 = philooppred i1 %123, i32 %114, i32 %120
  %117 = sext i32 %.19 to i64
  %118 = getelementptr inbounds [6 x [3 x i32]], ptr @llike, i64 0, i64 5
  %119 = getelementptr inbounds [3 x i32], ptr %118, i64 0, i64 %117
  %120 = predload i32 ptr %119, i32 %116
  %121 = icmp slt i32 %120, %.267
  %spec.select1 = select i1 %121, i32 %120, i32 %.267
  %spec.select2 = select i1 %121, i32 %.19, i32 %.018
  %122 = add nsw i32 %.19, 1
  %123 = icmp slt i32 %122, 3
  %124 = steeroutdata reverse i32 %spec.select2, i1 %123
  %125 = steeroutpred reverse i32 %120, i1 %123
  br i1 %123, label %115, label %126

126:                                              ; preds = %115
  %127 = getelementptr inbounds nuw i32, ptr %4, i64 5
  %128 = storeout i32 %124, ptr %127
  br label %129

129:                                              ; preds = %166, %126
  %130 = philoopdatapath pred %170, i32 [ %124, %126 ], [ %163, %166 ]
  %131 = philoopdatapath pred %170, ptr [ %2, %126 ], [ %131, %166 ]
  %132 = philoopdatapath pred %170, ptr [ %4, %126 ], [ %132, %166 ]
  %.11013 = philoopdatapath pred %170, i32 [ %10, %126 ], [ %169, %166 ]
  %133 = philooppred i1 %170, i32 %111, i32 %165
  %134 = philooppred i1 %170, i32 %128, i32 %168
  %135 = philooppred i1 %170, i32 %125, i32 %164
  %136 = steeroutdata predicted gen i32 0, i32 %.11013
  %137 = steeroutdata predicted gen i32 1, i32 %.11013
  %138 = sext i32 %.11013 to i64
  %139 = getelementptr inbounds [6 x [3 x i32]], ptr @llike, i64 0, i64 %138
  %140 = predload i32 ptr %139, i32 %135
  %141 = sext i32 %130 to i64
  %142 = getelementptr inbounds i32, ptr %131, i64 %141
  %143 = predload i32 ptr %142, i32 %133
  %144 = add nsw i32 %140, %143
  br label %145

145:                                              ; preds = %145, %129
  %.212 = philoopdatapath pred %162, i32 [ %137, %129 ], [ %161, %145 ]
  %.2311 = philoopdatapath pred %162, i32 [ %136, %129 ], [ %spec.select4, %145 ]
  %146 = philoopdatapath pred %162, ptr [ %139, %129 ], [ %146, %145 ]
  %147 = philoopdatapath pred %162, i32 [ %130, %129 ], [ %147, %145 ]
  %148 = philoopdatapath pred %162, ptr [ %131, %129 ], [ %148, %145 ]
  %.410 = philoopdatapath pred %162, i32 [ %144, %129 ], [ %spec.select3, %145 ]
  %149 = philooppred i1 %162, i32 %143, i32 %158
  %150 = philooppred i1 %162, i32 %140, i32 %153
  %151 = sext i32 %.212 to i64
  %152 = getelementptr inbounds [3 x i32], ptr %146, i64 0, i64 %151
  %153 = predload i32 ptr %152, i32 %150
  %154 = mul nsw i32 %.212, 3
  %155 = add nsw i32 %154, %147
  %156 = sext i32 %155 to i64
  %157 = getelementptr inbounds i32, ptr %148, i64 %156
  %158 = predload i32 ptr %157, i32 %149
  %159 = add nsw i32 %153, %158
  %160 = icmp slt i32 %159, %.410
  %spec.select3 = select i1 %160, i32 %159, i32 %.410
  %spec.select4 = select i1 %160, i32 %.212, i32 %.2311
  %161 = add nsw i32 %.212, 1
  %162 = icmp slt i32 %161, 3
  %163 = steeroutdata reverse i32 %spec.select4, i1 %162
  %164 = steeroutpred reverse i32 %153, i1 %162
  %165 = steeroutpred reverse i32 %158, i1 %162
  br i1 %162, label %145, label %166

166:                                              ; preds = %145
  %167 = getelementptr inbounds i32, ptr %132, i64 %138
  %168 = predstore i32 %163, ptr %167, i32 %134
  %169 = sub nsw i32 %.11013, 1
  %170 = icmp sge i32 %169, 0
  %171 = steeroutpred reverse i32 %164, i1 %170
  %172 = steeroutpred reverse i32 %168, i1 %170
  %173 = steeroutpred reverse i32 %165, i1 %170
  br i1 %170, label %129, label %174

174:                                              ; preds = %166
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
