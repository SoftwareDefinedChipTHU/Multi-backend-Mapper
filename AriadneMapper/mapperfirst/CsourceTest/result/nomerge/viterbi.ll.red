@llike=6x3xi32
def i32 @viterbi with params: ptr %0, ptr %1, ptr %2, ptr %3, ptr %4, params end
entry:
    %4=loadi ptr  23
    %3=loadi ptr  22
    %2=loadi ptr  21
    %1=loadi ptr  20
    %0=loadi ptr  19
    %6=gen i32 pred 1 0
    %7=gen i32 pred 1 1
    %8=gen i32 pred 1 1
    %9=gen i32 pred 1 0
    %10=gen i32 pred 1 4
    %brsyi0=br label %11

11:
    %12=philoopdata ptr pred %32 %1 %12
    %13=philoopdata ptr pred %32 %0 %13
    %14=philoopdata ptr pred %32 %3 %14
    %.02=philoopdata i32 pred %32 %6 %31
    %15=philoopcontrol i32 pred %32 1 %30
    %16=philoopcontrol i32 pred %32 1 %27
    %17=philoopcontrol i32 pred %32 1 %23
    %18=philoopcontrol i32 pred %32 1 %21
    %20=add ptr  %.02 %12
    %21=loadi i32 pred %18 %20
    %22=mul i32  %.02 3
    %23=loadi i32 pred %17 %13
    %24=add i32  %22 %23
    %26=add ptr  %24 %14
    %27=loadi i32 pred %16 %26
    %28=add i32  %21 %27
    %29=add ptr  1 %.02
    %30=storei i32 pred %15 %28 %29
    %31=add i32  %.02 1
    %32=slt i32  %31 3
    %35=loopout reverse i32 pred %32 %27
    %36=loopout reverse i32 pred %32 %30
    %brsyi2=br i1 %32 label %11 label %.preheader1

.preheader1:
    %brsyi1=br label %.preheader

.preheader:
    %37=philoopdata ptr pred %107 %2 %37
    %38=philoopdata ptr pred %107 %0 %38
    %39=philoopdata ptr pred %107 %3 %39
    %.096=philoopdata i32 pred %107 %7 %106
    %40=philoopcontrol i32 pred %107 1 %104
    %41=philoopcontrol i32 pred %107 1 %103
    %42=philoopcontrol i32 pred %107 %36 %102
    %43=philoopcontrol i32 pred %107 %35 %101
    %44=gen i32 pred %.096 0
    %brsyi3=br label %45

45:
    %46=philoopdata i32 pred %100 %.096 %46
    %47=philoopdata ptr pred %100 %37 %47
    %48=philoopdata ptr pred %100 %38 %48
    %49=philoopdata ptr pred %100 %39 %49
    %.085=philoopdata i32 pred %100 %44 %99
    %50=philoopcontrol i32 pred %100 %40 %94
    %51=philoopcontrol i32 pred %100 %41 %66
    %52=philoopcontrol i32 pred %100 %42 %98
    %53=philoopcontrol i32 pred %100 %43 %70
    %54=gen i32 pred %.085 1
    %55=sub i32  %46 1
    %mulsyi27=mul ptr  %55 3
    %57=add ptr  1 %mulsyi27
    %58=loadi i32 pred %52 %57
    %60=add ptr  %.085 %47
    %61=loadi i32 pred %50 %60
    %62=add i32  %58 %61
    %63=mul i32  %.085 3
    %65=add ptr  %46 %48
    %66=loadi i32 pred %51 %65
    %67=add i32  %63 %66
    %69=add ptr  %67 %49
    %70=loadi i32 pred %53 %69
    %71=add i32  %62 %70
    %brsyi4=br label %72

72:
    %.044=philoopdata i32 pred %91 %71 %spec.select
    %73=philoopdata ptr pred %91 %57 %73
    %74=philoopdata i32 pred %91 %.085 %74
    %75=philoopdata ptr pred %91 %47 %75
    %76=philoopdata i32 pred %91 %70 %76
    %.0113=philoopdata i32 pred %91 %54 %90
    %77=philoopcontrol i32 pred %91 %61 %86
    %78=philoopcontrol i32 pred %91 %58 %81
    %80=add ptr  %.0113 %73
    %81=loadi i32 pred %78 %80
    %82=mul i32  %.0113 3
    %83=add i32  %82 %74
    %85=add ptr  %83 %75
    %86=loadi i32 pred %77 %85
    %87=add i32  %81 %86
    %88=add i32  %87 %76
    %89=slt i32  %88 %.044
    %borsyi5=bor i32 pred %89 %88 0
    %borsyi6=loopout reverse i32 pred %89 %.044
    %spec.select=phibranchdata i32 pred %89 %borsyi5 %borsyi6
    %90=add i32  %.0113 1
    %91=slt i32  %90 3
    %92=loopout reverse i32 pred %91 %spec.select
    %93=loopout reverse i32 pred %91 %81
    %94=loopout reverse i32 pred %91 %86
    %brsyi7=br i1 %91 label %72 label %95

95:
    %mulsyi33=mul ptr  %46 3
    %96=add ptr  1 %mulsyi33
    %97=add ptr  %.085 %96
    %98=storei i32 pred %93 %92 %97
    %99=add i32  %.085 1
    %100=slt i32  %99 3
    %101=loopout reverse i32 pred %100 %70
    %102=loopout reverse i32 pred %100 %98
    %103=loopout reverse i32 pred %100 %66
    %104=loopout reverse i32 pred %100 %94
    %brsyi8=br i1 %100 label %45 label %105

105:
    %106=add i32  %.096 1
    %107=slt i32  %106 6
    %109=loopout reverse i32 pred %107 %102
    %111=loopout reverse i32 pred %107 %104
    %brsyi9=br i1 %107 label %.preheader label %112

112:
    %114=loadi i32 pred %109 16
    %brsyi10=br label %115

115:
    %.19=philoopdata i32 pred %123 %8 %122
    %.018=philoopdata i32 pred %123 %9 %spec.select2
    %.267=philoopdata i32 pred %123 %114 %spec.select1
    %116=philoopcontrol i32 pred %123 %114 %120
    %119=add ptr  %.19 16
    %120=loadi i32 pred %116 %119
    %121=slt i32  %120 %.267
    %borsyi11=bor i32 pred %121 %120 0
    %borsyi12=loopout reverse i32 pred %121 %.267
    %spec.select1=phibranchdata i32 pred %121 %borsyi11 %borsyi12
    %borsyi13=bor i32 pred %121 %.19 0
    %borsyi14=loopout reverse i32 pred %121 %.018
    %spec.select2=phibranchdata i32 pred %121 %borsyi13 %borsyi14
    %122=add i32  %.19 1
    %123=slt i32  %122 3
    %124=loopout reverse i32 pred %123 %spec.select2
    %125=loopout reverse i32 pred %123 %120
    %brsyi15=br i1 %123 label %115 label %126

126:
    %127=add ptr  5 %4
    %128=storei i32  %124 %127
    %brsyi16=br label %129

129:
    %130=philoopdata i32 pred %170 %124 %163
    %131=philoopdata ptr pred %170 %2 %131
    %132=philoopdata ptr pred %170 %4 %132
    %.11013=philoopdata i32 pred %170 %10 %169
    %133=philoopcontrol i32 pred %170 %111 %165
    %134=philoopcontrol i32 pred %170 %128 %168
    %135=philoopcontrol i32 pred %170 %125 %164
    %136=gen i32 pred %.11013 0
    %137=gen i32 pred %.11013 1
    %mulsyi36=mul ptr  %.11013 3
    %139=add ptr  1 %mulsyi36
    %140=loadi i32 pred %135 %139
    %142=add ptr  %130 %131
    %143=loadi i32 pred %133 %142
    %144=add i32  %140 %143
    %brsyi17=br label %145

145:
    %.212=philoopdata i32 pred %162 %137 %161
    %.2311=philoopdata i32 pred %162 %136 %spec.select4
    %146=philoopdata ptr pred %162 %139 %146
    %147=philoopdata i32 pred %162 %130 %147
    %148=philoopdata ptr pred %162 %131 %148
    %.410=philoopdata i32 pred %162 %144 %spec.select3
    %149=philoopcontrol i32 pred %162 %143 %158
    %150=philoopcontrol i32 pred %162 %140 %153
    %152=add ptr  %.212 %146
    %153=loadi i32 pred %150 %152
    %154=mul i32  %.212 3
    %155=add i32  %154 %147
    %157=add ptr  %155 %148
    %158=loadi i32 pred %149 %157
    %159=add i32  %153 %158
    %160=slt i32  %159 %.410
    %borsyi18=bor i32 pred %160 %159 0
    %borsyi19=loopout reverse i32 pred %160 %.410
    %spec.select3=phibranchdata i32 pred %160 %borsyi18 %borsyi19
    %borsyi20=bor i32 pred %160 %.212 0
    %borsyi21=loopout reverse i32 pred %160 %.2311
    %spec.select4=phibranchdata i32 pred %160 %borsyi20 %borsyi21
    %161=add i32  %.212 1
    %162=slt i32  %161 3
    %163=loopout reverse i32 pred %162 %spec.select4
    %164=loopout reverse i32 pred %162 %153
    %165=loopout reverse i32 pred %162 %158
    %brsyi22=br i1 %162 label %145 label %166

166:
    %167=add ptr  %.11013 %132
    %168=storei i32 pred %134 %163 %167
    %169=sub i32  %.11013 1
    %170=sgeq i32  %169 0
    %brsyi23=br i1 %170 label %129 label %174

174:

@viterbi end
