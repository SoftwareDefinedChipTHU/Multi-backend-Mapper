def void @bbgemm with params: ptr %0, ptr %1, ptr %2, params end
entry:
    %2=loadi ptr  3
    %1=loadi ptr  2
    %0=loadi ptr  1
    %4=gen i32 pred 1 0
    %brsyi0=br label %.preheader2

.preheader2:
    %5=philoopdata ptr pred %72 %0 %5
    %6=philoopdata ptr pred %72 %1 %6
    %7=philoopdata ptr pred %72 %2 %7
    %.015=philoopdata i32 pred %72 %4 %71
    %8=gen i32 pred %.015 0
    %brsyi1=br label %.preheader1

.preheader1:
    %9=philoopdata ptr pred %69 %5 %9
    %10=philoopdata i32 pred %69 %.015 %10
    %11=philoopdata ptr pred %69 %6 %11
    %12=philoopdata ptr pred %69 %7 %12
    %.04=philoopdata i32 pred %69 %8 %68
    %13=gen i32 pred %.04 0
    %brsyi2=br label %.preheader

.preheader:
    %14=philoopdata i32 pred %66 %.04 %14
    %15=philoopdata ptr pred %66 %9 %15
    %16=philoopdata i32 pred %66 %10 %16
    %17=philoopdata ptr pred %66 %11 %17
    %18=philoopdata ptr pred %66 %12 %18
    %.033=philoopdata i32 pred %66 %13 %65
    %19=gen i32 pred %.033 0
    %brsyi3=br label %20

20:
    %21=philoopdata i32 pred %63 %.033 %21
    %22=philoopdata i32 pred %63 %14 %22
    %23=philoopdata ptr pred %63 %15 %23
    %24=philoopdata i32 pred %63 %16 %24
    %25=philoopdata ptr pred %63 %17 %25
    %26=philoopdata ptr pred %63 %18 %26
    %.042=philoopdata i32 pred %63 %19 %62
    %27=philoopcontrol i32 pred %63 %.033 %36
    %28=gen i32 pred %.042 0
    %29=mul i32  %21 8
    %30=add i32  %.042 %22
    %31=mul i32  %30 8
    %32=add i32  %29 %.042
    %33=add i32  %32 %22
    %35=add ptr  %33 %23
    %36=loadi i32 pred %27 %35
    %brsyi4=br label %37

37:
    %38=philoopdata i32 pred %60 %31 %38
    %39=philoopdata i32 pred %60 %24 %39
    %40=philoopdata ptr pred %60 %25 %40
    %41=philoopdata i32 pred %60 %36 %41
    %42=philoopdata i32 pred %60 %29 %42
    %43=philoopdata ptr pred %60 %26 %43
    %.021=philoopdata i32 pred %60 %28 %59
    %44=philoopcontrol i32 pred %60 %.042 %58
    %45=philoopcontrol i32 pred %60 %.042 %50
    %46=add i32  %38 %.021
    %47=add i32  %46 %39
    %49=add ptr  %47 %40
    %50=loadi i32 pred %45 %49
    %51=mul i32  %41 %50
    %52=add i32  %42 %.021
    %53=add i32  %52 %39
    %55=add ptr  %53 %43
    %56=loadi i32 pred %44 %55
    %57=add i32  %56 %51
    %58=storei i32 pred %56 %57 %55
    %59=add i32  %.021 1
    %60=slt i32  %59 4
    %brsyi5=br i1 %60 label %37 label %61

61:
    %62=add i32  %.042 1
    %63=slt i32  %62 4
    %brsyi6=br i1 %63 label %20 label %64

64:
    %65=add i32  %.033 1
    %66=slt i32  %65 8
    %brsyi7=br i1 %66 label %.preheader label %67

67:
    %68=add i32  %.04 4
    %69=slt i32  %68 8
    %brsyi8=br i1 %69 label %.preheader1 label %70

70:
    %71=add i32  %.015 4
    %72=slt i32  %71 8
    %brsyi9=br i1 %72 label %.preheader2 label %73

73:

@bbgemm end
