@y=100xi32
@a=100x100xi32
@x=100xi32
def i32 @triangular with params: i32 %0, params end
entry:
    %2=gen i32 pred 1 99
    %brsyi0=br label %3

3:
    %.014=philoopdata i32 pred %41 %2 %10
    %4=philoopcontrol i32 pred %41 1 %23
    %5=philoopcontrol i32 pred %41 1 %24
    %6=philoopcontrol i32 pred %41 1 %40
    %8=add ptr  1 %.014
    %9=loadi i32 pred %6 %8
    %10=sub i32  %.014 1
    %11=sgeq i32  %10 0
    %12=loopout i64 pred %11 %.014
    %13=loopout i32 pred %11 %9
    %14=loopout i32 pred %11 %10
    %15=loopout reverse i32 pred %11 %9
    %16=gen i32 pred %5 1
    %17=bor reverse i32 pred %11 %16 0
    %18=bor i32 pred %11 %16 0
    %19=gen i32 pred %4 1
    %20=bor reverse i32 pred %11 %19 0
    %21=bor i32 pred %11 %19 0
    %brsyi1=br i1 %11 label %.lr.ph label %Flow

Flow:
    %22=phibranchdata i32 pred %11 %37 %15
    %23=phibranchcontrol i32 pred %11 %38 %20
    %24=phibranchcontrol i32 pred %11 %.pre %17
    %brsyi3=br label %39

.lr.ph:
    %.phi.trans.insert=add ptr  10101 %12
    %.pre=loadi i32 pred %18 %.phi.trans.insert
    %brsyi2=br label %25

39:
    %40=storei i32 pred %9 %22 %8
    %41=sgeq i32  %10 1
    %brsyi6=br i1 %41 label %3 label %45

25:
    %.03=philoopdata i32 pred %36 %13 %34
    %26=philoopdata i64 pred %36 %12 %26
    %27=philoopdata i32 pred %36 %.pre %27
    %.021=philoopdata i32 pred %36 %14 %35
    %28=philoopcontrol i32 pred %36 %21 %32
    %mulsyi8=mul ptr  %.021 100
    %30=add ptr  101 %mulsyi8
    %31=add ptr  %26 %30
    %32=loadi i32 pred %28 %31
    %33=mul i32  %32 %27
    %34=sub i32  %.03 %33
    %35=sub i32  %.021 1
    %36=sgeq i32  %35 0
    %37=loopout reverse i32 pred %36 %34
    %38=loopout reverse i32 pred %36 %32
    %brsyi4=br i1 %36 label %25 label %._crit_edge

45:

._crit_edge:
    %brsyi5=br label %Flow

@triangular end
