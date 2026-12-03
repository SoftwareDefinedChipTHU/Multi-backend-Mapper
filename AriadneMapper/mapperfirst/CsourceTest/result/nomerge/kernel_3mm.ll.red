@A=5x5xi32
@B=5x5xi32
@E=5x5xi32
@C=5x5xi32
@D=5x5xi32
@F=5x5xi32
@G=5x5xi32
def i32 @kernel_3mm with params: i32 %0, params end
entry:
    %2=gen i32 pred 1 0
    %3=gen i32 pred 1 0
    %4=gen i32 pred 1 0
    %brsyi0=br label %.preheader7

.preheader7:
    %.014=philoopdata i32 pred %40 %2 %39
    %5=philoopcontrol i32 pred %40 1 %37
    %6=gen i32 pred %.014 0
    %brsyi1=br label %.preheader6

.preheader6:
    %7=philoopdata i32 pred %36 %.014 %7
    %.023=philoopdata i32 pred %36 %6 %35
    %8=philoopcontrol i32 pred %36 %5 %34
    %9=gen i32 pred %.023 0
    %brsyi3=br label %10

10:
    %.042=philoopdata i32 pred %27 %9 %26
    %11=philoopdata i32 pred %27 %7 %11
    %12=philoopdata i32 pred %27 %.023 %12
    %.081=philoopdata i32 pred %27 %9 %25
    %13=philoopcontrol i32 pred %27 %.023 %23
    %14=philoopcontrol i32 pred %27 %.023 %19
    %mulsyi19=mul ptr  %11 5
    %16=add ptr  1 %mulsyi19
    %18=add ptr  %.042 %16
    %19=loadi i32 pred %14 %18
    %mulsyi21=mul ptr  %.042 5
    %20=add ptr  26 %mulsyi21
    %22=add ptr  %12 %20
    %23=loadi i32 pred %13 %22
    %24=mul i32  %19 %23
    %25=add i32  %.081 %24
    %26=add i32  %.042 1
    %27=slt i32  %26 5
    %28=loopout reverse i64 pred %27 %11
    %29=loopout reverse i64 pred %27 %12
    %30=loopout reverse i32 pred %27 %25
    %brsyi4=br i1 %27 label %10 label %31

31:
    %mulsyi23=mul ptr  %28 5
    %32=add ptr  51 %mulsyi23
    %33=add ptr  %29 %32
    %34=storei i32 pred %8 %30 %33
    %35=add i32  %.023 1
    %36=slt i32  %35 5
    %37=loopout reverse i32 pred %36 %34
    %brsyi5=br i1 %36 label %.preheader6 label %38

38:
    %39=add i32  %.014 1
    %40=slt i32  %39 5
    %41=loopout reverse i32 pred %40 %37
    %brsyi6=br i1 %40 label %.preheader7 label %.preheader5

.preheader5:
    %brsyi2=br label %.preheader4

.preheader4:
    %.139=philoopdata i32 pred %77 %3 %76
    %42=philoopcontrol i32 pred %77 1 %74
    %43=gen i32 pred %.139 0
    %brsyi7=br label %.preheader3

.preheader3:
    %44=philoopdata i32 pred %73 %.139 %44
    %.068=philoopdata i32 pred %73 %43 %72
    %45=philoopcontrol i32 pred %73 %42 %71
    %46=gen i32 pred %.068 0
    %brsyi9=br label %47

47:
    %.07=philoopdata i32 pred %64 %46 %62
    %48=philoopdata i32 pred %64 %44 %48
    %49=philoopdata i32 pred %64 %.068 %49
    %.055=philoopdata i32 pred %64 %46 %63
    %50=philoopcontrol i32 pred %64 %.068 %60
    %51=philoopcontrol i32 pred %64 %.068 %56
    %mulsyi25=mul ptr  %48 5
    %53=add ptr  76 %mulsyi25
    %55=add ptr  %.055 %53
    %56=loadi i32 pred %51 %55
    %mulsyi27=mul ptr  %.055 5
    %57=add ptr  101 %mulsyi27
    %59=add ptr  %49 %57
    %60=loadi i32 pred %50 %59
    %61=mul i32  %56 %60
    %62=add i32  %.07 %61
    %63=add i32  %.055 1
    %64=slt i32  %63 5
    %65=loopout reverse i64 pred %64 %48
    %66=loopout reverse i64 pred %64 %49
    %67=loopout reverse i32 pred %64 %62
    %brsyi10=br i1 %64 label %47 label %68

68:
    %mulsyi29=mul ptr  %65 5
    %69=add ptr  126 %mulsyi29
    %70=add ptr  %66 %69
    %71=storei i32 pred %45 %67 %70
    %72=add i32  %.068 1
    %73=slt i32  %72 5
    %74=loopout reverse i32 pred %73 %71
    %brsyi11=br i1 %73 label %.preheader3 label %75

75:
    %76=add i32  %.139 1
    %77=slt i32  %76 5
    %78=loopout reverse i32 pred %77 %74
    %brsyi12=br i1 %77 label %.preheader4 label %.preheader2

.preheader2:
    %brsyi8=br label %.preheader1

.preheader1:
    %.113=philoopdata i32 pred %120 %4 %119
    %79=philoopcontrol i32 pred %120 %78 %117
    %80=philoopcontrol i32 pred %120 %41 %116
    %81=gen i32 pred %.113 0
    %brsyi13=br label %.preheader

.preheader:
    %82=philoopdata i32 pred %115 %.113 %82
    %.1712=philoopdata i32 pred %115 %81 %114
    %83=philoopcontrol i32 pred %115 %.113 %113
    %84=philoopcontrol i32 pred %115 %79 %109
    %85=philoopcontrol i32 pred %115 %80 %108
    %86=gen i32 pred %.1712 0
    %brsyi14=br label %87

87:
    %.211=philoopdata i32 pred %104 %86 %103
    %88=philoopdata i32 pred %104 %82 %88
    %89=philoopdata i32 pred %104 %.1712 %89
    %.1910=philoopdata i32 pred %104 %86 %102
    %90=philoopcontrol i32 pred %104 %84 %100
    %91=philoopcontrol i32 pred %104 %85 %96
    %mulsyi31=mul ptr  %88 5
    %93=add ptr  51 %mulsyi31
    %95=add ptr  %.211 %93
    %96=loadi i32 pred %91 %95
    %mulsyi33=mul ptr  %.211 5
    %97=add ptr  126 %mulsyi33
    %99=add ptr  %89 %97
    %100=loadi i32 pred %90 %99
    %101=mul i32  %96 %100
    %102=add i32  %.1910 %101
    %103=add i32  %.211 1
    %104=slt i32  %103 5
    %105=loopout reverse i64 pred %104 %88
    %106=loopout reverse i64 pred %104 %89
    %107=loopout reverse i32 pred %104 %102
    %108=loopout reverse i32 pred %104 %96
    %109=loopout reverse i32 pred %104 %100
    %brsyi15=br i1 %104 label %87 label %110

110:
    %mulsyi35=mul ptr  %105 5
    %111=add ptr  151 %mulsyi35
    %112=add ptr  %106 %111
    %113=storei i32 pred %83 %107 %112
    %114=add i32  %.1712 1
    %115=slt i32  %114 5
    %116=loopout reverse i32 pred %115 %108
    %117=loopout reverse i32 pred %115 %109
    %brsyi16=br i1 %115 label %.preheader label %118

118:
    %119=add i32  %.113 1
    %120=slt i32  %119 5
    %brsyi17=br i1 %120 label %.preheader1 label %123

123:

@kernel_3mm end
