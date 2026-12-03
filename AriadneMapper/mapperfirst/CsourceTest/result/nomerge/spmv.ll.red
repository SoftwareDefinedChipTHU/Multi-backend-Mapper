def void @spmv with params: ptr %0, ptr %1, ptr %2, ptr %3, ptr %4, params end
entry:
    %4=loadi ptr  5
    %3=loadi ptr  4
    %2=loadi ptr  3
    %1=loadi ptr  2
    %0=loadi ptr  1
    %6=gen i32 pred 1 0
    %brsyi0=br label %7

7:
    %8=philoopdata ptr pred %73 %2 %8
    %9=philoopdata ptr pred %73 %0 %9
    %10=philoopdata ptr pred %73 %1 %10
    %11=philoopdata ptr pred %73 %3 %11
    %12=philoopdata ptr pred %73 %4 %12
    %.024=philoopdata i32 pred %73 %6 %22
    %13=philoopcontrol i32 pred %73 1 %72
    %14=philoopcontrol i32 pred %73 1 %43
    %15=philoopcontrol i32 pred %73 1 %44
    %16=philoopcontrol i32 pred %73 1 %45
    %17=philoopcontrol i32 pred %73 1 %25
    %18=philoopcontrol i32 pred %73 1 %21
    %20=add ptr  %.024 %8
    %21=loadi i32 pred %18 %20
    %22=add i32  %.024 1
    %24=add ptr  %22 %8
    %25=loadi i32 pred %17 %24
    %26=slt i32  %21 %25
    %27=loopout i32 pred %26 0
    %28=loopout i32 pred %26 %21
    %29=loopout ptr pred %26 %9
    %30=loopout ptr pred %26 %10
    %31=loopout ptr pred %26 %11
    %32=loopout i32 pred %26 %25
    %33=gen i32 pred %16 1
    %34=bor reverse i32 pred %26 %33 0
    %35=bor i32 pred %26 %33 0
    %36=gen i32 pred %15 1
    %37=bor reverse i32 pred %26 %36 0
    %38=bor i32 pred %26 %36 0
    %39=gen i32 pred %14 1
    %40=bor reverse i32 pred %26 %39 0
    %41=bor i32 pred %26 %39 0
    %brsyi1=br i1 %26 label %.lr.ph label %Flow

Flow:
    %42=phibranchdata i32 pred %26 %66 0
    %43=phibranchcontrol i32 pred %26 %69 %40
    %44=phibranchcontrol i32 pred %26 %68 %37
    %45=phibranchcontrol i32 pred %26 %67 %34
    %brsyi3=br label %70

.lr.ph:
    %brsyi2=br label %46

70:
    %71=add ptr  %.024 %12
    %72=storei i32 pred %13 %42 %71
    %73=slt i32  %22 50
    %brsyi6=br i1 %73 label %7 label %80

46:
    %.03=philoopdata i32 pred %65 %27 %63
    %47=philoopdata ptr pred %65 %29 %47
    %48=philoopdata ptr pred %65 %30 %48
    %49=philoopdata ptr pred %65 %31 %49
    %50=philoopdata i32 pred %65 %32 %50
    %.011=philoopdata i32 pred %65 %28 %64
    %51=philoopcontrol i32 pred %65 %41 %61
    %52=philoopcontrol i32 pred %65 %38 %58
    %53=philoopcontrol i32 pred %65 %35 %56
    %55=add ptr  %.011 %47
    %56=loadi i32 pred %53 %55
    %57=add ptr  %.011 %48
    %58=loadi i32 pred %52 %57
    %60=add ptr  %58 %49
    %61=loadi i32 pred %51 %60
    %62=mul i32  %56 %61
    %63=add i32  %.03 %62
    %64=add i32  %.011 1
    %65=slt i32  %64 %50
    %66=loopout reverse i32 pred %65 %63
    %67=loopout reverse i32 pred %65 %56
    %68=loopout reverse i32 pred %65 %58
    %69=loopout reverse i32 pred %65 %61
    %brsyi4=br i1 %65 label %46 label %._crit_edge

80:

._crit_edge:
    %brsyi5=br label %Flow

@spmv end
