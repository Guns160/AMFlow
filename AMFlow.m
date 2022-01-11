(* ::Package:: *)

(* ::Subsection::Closed:: *)
(*Begin*)


BeginPackage["AMFlow`"];


(*ibp-interface functions, should be defined in ibp_interface/REDUCER/interface.m*)
SetReducerOptions::usage = "SetReducerOptions[opt] sets options for current ibp reducer.";
IBPSystem::usage = "IBPSystem[top,rank,dot,preferred,dir] sets up ibp system, nothing returned.";
AnalyticReduction::usage = "AnalyticReduction[target] reduces target integrals, a doublet {masters, rules} is returned.";
DifferentialEquation::usage = "DifferentialEquation[inv] sets up the differential equations of master integrals with respect to invariants, a triplet {master, inv, diffeq} is returned.";


AMFlow::usage = "AMFlow[key] returns the global object associated with key used during auxiliary mass flow.";


InitializePackage::usage = "InitializePackage[] initializes the package.";
SetAMFOptions::usage = "SetAMFOptions[opt] sets auxiliary mass flow options.";
SetReductionOptions::usage = "SetReductionOptions[opt] sets reduction options.";
PrintOptions::usage = "PrintOptions[func, ctx] prints options for a function.";


RunCommand::usage = "RunCommand[command] executes the command in a new shell.";
GetFile::usage = "GetFile[file] gets mathematica readable file.";
DeleteDir::usage = "DeleteDir[dir] deletes the directory completely.";
CreateDir::usage = "CreateDir[dir] creates the directory.";
ToStringInput::usage = "ToStringInput[exp] transforms exp to string with InputForm.";
StringToTemplate::usage = "StringToTemplate[stringlist] transforms a list of string into a string template.";
SameSetQ::usage = "SameSetQ[set1, set2] tests whether the two sets are the same.";
DynamicPartition::usage = "DynamicPartition[list, part] divides the list into several parts with different length according to part.";
MaximalGroup::usage = "MaximalGroup[matrix] gives the maximal independent set of row vectors.";


ToJ::usage = "ToJ[list] generates a j_integral.";
FromJ::usage = "FromJ[jint] generates the index of a j_integral.";
JSector::usage = "JSector[jint] returns the sector which jint belongs to.";
GetTopSector::usage = "GetTopSector[jints] returns the top sector.";
GetTopPosition::usage = "GetTopPosition[jints] returns the indices for top sector.";
JProp::usage = "JProp[jint] returns the number of propagators.";
JDot::usage = "JDot[jint] returns the number of dots.";
JRank::usage = "JRank[jint] returns the rank.";
IntegralWeight::usage = "IntegralWeight[jint] returns the weight of the integral.";
SortIntegrals::usage = "SortIntegrals[list] sorts a list of integrals by their weight.";
ToSquare::usage = "ToSquare[prop] gives the corresponding momentum and mass, such that prop==momentum^2+mass.";
ToSquareAll::usage = "ToSquareAll[props] returns the momenta and masses.";
SPList::usage = "a list of complete scalar products construced by loop momenta and external legs.";
SPListSymbol::usage = "a list of symbol, {SP1, SP2, ...}.";
DListSymbol::usage = "a list of symbol, {D1, D2, ...}.";
GetPropagatorMatrix::usage = "GetPropagatorMatrix[prop, splist] returns the coefficient matrix of prop in terms of splist.";
CheckCompleteness::usage = "CheckCompleteness[] checks the completeness of Propagator.";
ToComplete::usage = "ToComplete[de] generates a complete set of denominators in terms of SPListSymbol.";
SPListRule::usage = "SPListRule[de] solves SPListSymbol in terms of DListSymbol.";
FeynmanPara::usage = "FeynmanPara[n] returns {x1, x2, ..., xn}.";
EvaluateABC::usage = "EvaluateABC[deno] returns ingredients for computation of graph polynomial.";
EvaluateUF::usage = "EvaluateUF[deno] returns graph polynomial U, F0 and mass term.";


AnalyzeComponent::usage = "AnalyzeComponent[u, f, massterm] gives basic information of the component.";
AnalyzeTopology::usage = "AnalyzeTopology[{u, f, massterm}, cutpara] gives the basic information of the topology.";
AllPossiblePosition::usage = "AllPossiblePosition[info] gives all possible positions to insert eta.";
MassMode::usage = "MassMode[allposi] returns possible choice in mass mode.";
PropagatorMode::usage = "PropagatorMode[allposi] returns possible choice in propagator mode.";
LoopMode::usage = "LoopMode[allposi] returns possible choice in loop mode.";
BranchMode::usage = "BranchMode[allposi] returns possible choice in branch mode.";
AllMode::usage = "AllMode[allposi] returns possible choice in all mode.";
AMFCandidate::usage = "AMFCandidate[info, modefunc] returns possible choices to insert eta.";
AMFPosition::usage = "AMFPosition[topposi, modefunc] returns a possible choice to insert eta.";


BranchToLoop::usage = "BranchToLoop[branch] generates a rule which can transforms loop momenta of branches into standard ones.";
BranchScale::usage = "BranchScale[branches, patt] returns whether momenta of branches are large or small.";
FindAllRegion::usage = "FindAllRegion[topposi] gives all possible retions near the infinity.";
RegionRule::usage = "RegionRule[patt] gives a transformation rule of loop momenta with given pattern.";
RegionPower::usage = "RegionPower[integrals, region] gives the leading power of integrals in the given region.";


FactorSum::usage = "FactorSum[sum] simplifies a summation.";
SimplifyIntegrand::usage = "SimplifyIntegrand[integrand] simplifies a integrand.";
BoundaryIntegrands::usage = "BoundaryIntegrands[integrals,border,region] gives boundary integrands corresponding to given integrals in given given with given boundary orders. ";
ApartRationals::usage = "ApartRationals[rationls] performs partial fraction to a list of rational functions.";
LaportaIntegrals::usage = "LaportaIntegrals[term] transforms a term into Larporta's notation.";
BoundaryIntegrals::usage = "BoundaryIntegrals[completede, integrands] generates boundary integrals.";
ReduceBoundary::usage = "ReduceBoundary[integrals,border,region] reduces boundary integrals.";


TopologyMI::usage = "TopologyMI[info] returns the symbolic master integral.";
VacuumSymbol::usage = "VacuumSymbol[m,n] represents m-loop n-propagator single-mass vacuum integral.";
PhaseSpaceSymbol::usage = "PhaseSapceSymbol[n,m] represents phase-space volume of m-same-massive and (n-m)-massless particles.";
Vacuum::usage = "Vacuum[m,n] returns the results of m-loop n-propagator single-mass vacuum integral.";
Omega::usage = "Omega[d] returns the d-dim solid angle.";
PhaseSpace::usage = "PhaseSpace[n,m,k,s,msq] returns the k-th master integral for phase-space volume of m-same-massive and (n-m)-massless particles.";
PhaseSpaceInternal::usage = "PhaseSpaceInternal[n,m,k,s,msq] returns the k-th master integral for phase-space volume of m-same-massive and (n-m)-massless particles for internal usage.";
EvaluateBoundaryMI::usage = "EvaluateBoundaryMI[prop,cut,master] evaluates the boundary master integral as a function of eps.";


AMFDifferentialEquation::usage = "AMFDifferentialEquation[preferred, sysid] sets up the differential equation.";
GetAMFDifferentialEquation::usage = "GetAMFDifferentialEquation[sysid] gets from file the differential equations.";
AMFBoundaryOrder::usage = "AMFBoundaryOrder[sysid] determines the boundary orders.";
GetAMFBoundaryOrder::usage = "GetAMFBoundaryOrder[sysid] gets from file the boundary orders.";
AMFBoundaryCondition::usage = "AMFBoundaryCondition[sysid] reduces the boundary integrals.";
GetAMFBoundaryCondition::usage = "GetAMFBoundaryCondition[sysid] gets boundary conditions form file.";
AMFDirection::usage = "AMFDirection[direc, sysid] exports the direction for analytical continuation. direc should be one of: \"NegIm\", \"Im\", \"NegRe\", \"Re\"";
GetAMFDirection::usage = "GetAMFDirection[sysid] gets direction of analytica continuation from file.";
SystemDirectory::usage = "SystemDirectory[sysid] returns the working directory for system with sysid.";
AMFSystem::usage = "AMFSystem[etac,preferred,direction,sysid] sets up a single system.";
GetNextSystemID::usage = "GetNextSystemID[] returns id of next system in $AMFDirectory.";
AMFAllSystem::usage = "AMFAllSystem[preferred] sets up systems of differential equations and boundary conditions.";
GetSubSystemID::usage = "GetSubSystemID[sysid] gets sub-system ID for current system.";
AMFSolution::usage = "AMFSolution[sysid] solves current system.";
GetAMFSolution::usage = "GetAMFSolution[sysid] gets the solutions.";
AMFBoundaryMI::usage = "AMFBoundaryMI[boundarymi, sysid] exports the values of boundary master integrals.";
GetAMFBoundaryMI::usage = "GetAMFBoundaryMI[sysid] gets from file the boundary master integrals.";
AMFAllSolution::usage = "AMFAllSolution[epslist, sysid] evaluates master integrals with given values of eps for the given system.";


$AMFDirectory::usage = "directory for auxiliary mass flow.";
CacheDirectory::usage = "CacheDirectory[key] returns the cache directory determined by key.";
BlackBoxReduce::usage = "BlackBoxReduce[jints, jpreferred, key] performs black-box reduction.";
BlackBoxDiffeq::usage = "BlackBoxDiffeq[{jint1, jint2, ...}, vars, key] construct differential equations with {jint1, jint2,..} as preferred masters.";
BlackBoxAMFlow::usage = "BlackBoxAMF[{jint1, jint2, ...}, epslist, key] performs black-box auxiliary mass flow with {jint1, jint2, ...} as preferred masters.";
FitEps::usage = "FitEps[epslist,vlist,leading] fits a Laurant expansion with given interpolations.";
SolveIntegrals::usage = "SolveIntegrals[jints, goal, order] solves given integrals with given precision goal up to given eps order.";


Begin["`Private`"];


(* ::Subsection::Closed:: *)
(*common*)


(* ::Subsubsection::Closed:: *)
(*global variables*)


Family := AMFlow["Family"];
Loop := AMFlow["Loop"];
IndepLeg := Select[AMFlow["Leg"], !MemberQ[Keys[AMFlow["Conservation"]], #]&];
SPToSTU:= Module[{complete,keys,values,bare,full},
If[IndepLeg === {}, Return[{}]];
complete = Outer[Times, IndepLeg, IndepLeg]//Flatten//DeleteDuplicates;
keys = Expand[Keys[AMFlow["Replacement"]]/.AMFlow["Conservation"]];
values = Values[AMFlow["Replacement"]];
bare = Coefficient[#, complete]&/@keys;
full = Append[Transpose[bare],values]//Transpose;
If[MatrixRank[bare]<Length[complete], Print["error: insufficient replacement rules for all independent external scalar products."]; Abort[]];
If[MatrixRank[full]>Length[complete], Print["error: inconsistent replacement rules."]; Abort[]];
Thread[complete -> RowReduce[full][[;;Length[complete], -1]]]
];
Propagator := AMFlow["Propagator"]/.AMFlow["Conservation"];
Cut := AMFlow["Cut"];
IBPRule := AMFlow["Numeric"];
NThread := AMFlow["NThread"];


ep = Symbol["Global`eps"];
et = Symbol["Global`eta"];
$CTX = $Context;
$Current = DirectoryName[$InputFileName];
$DESolverPath = FileNameJoin[{$Current, "diffeq_solver", "DESolver.m"}];
$WolframPath = FileNameJoin[{$InstallationDirectory, "Executables", "wolfram"}];


(* ::Subsubsection::Closed:: *)
(*package*)


InitializePackage[]:=Block[{},
Print["--------------------------------------------------"];
Print["AMFlow: package loaded
Author: Xiao Liu and Yan-Qing Ma
Current version: master
Release date: DD/MM/YYYY"];
Print["--------------------------------------------------"];
SetAMFOptions@@Options[SetAMFOptions];
SetReductionOptions@@Options[SetReductionOptions];
Print["--------------------------------------------------"];
Print[
"To start, you need to define:
 - AMFlow[\"Family\"] as the name of the family (should be a symbol)
 - AMFlow[\"Loop\"] as a list of loop momenta like {l1, l2}
 - AMFlow[\"Leg\"] as a list of external legs like {p1, p2, p3}
 - AMFlow[\"Conservation\"] as a replacement rule of momentum conservation like {p3 -> -p1-p2}
 - AMFlow[\"Replacement\"] as a list of complete replacement rules for scalar products among external legs like {p1^2 -> 0, p2^2 -> 0, p3^2 -> s} 
 - AMFlow[\"Propagator\"] as a list of complete inverse propagators like {l1^2-msq, l2^2, (l1+l2+p1)^2, ...}
 - AMFlow[\"Cut\"] as a list of cut information like {1, 1, 1, 0, 0, 0, 0}, where '0' means uncut propagators and '1' means cut propagators
 - AMFlow[\"Numeric\"] as a list of replacement rules for involved mass scales like {s -> 100, msq -> 1}
 - AMFlow[\"NThread\"] as the number of threads in use"];
Print["--------------------------------------------------"];
];


Options[SetAMFOptions] = {"AMFMode" -> "MassMode", "WorkingPre" -> 200, "ChopPre" -> 20, "XOrder" -> 100, "ExtraXOrder" -> 20, "LearnXOrder" -> 30, "TestXOrder" -> 5};
SetAMFOptions[opt___]:=Block[{},
If[MemberQ[Keys[{opt}], "AMFMode"], $AMFMode = "AMFMode"/.{opt}];
If[MemberQ[Keys[{opt}], "WorkingPre"], $WorkingPre = "WorkingPre"/.{opt}];
If[MemberQ[Keys[{opt}], "ChopPre"], $ChopPre = "ChopPre"/.{opt}];
If[MemberQ[Keys[{opt}], "XOrder"], $XOrder = "XOrder"/.{opt}];
If[MemberQ[Keys[{opt}], "ExtraXOrder"], $ExtraXOrder = "ExtraXOrder"/.{opt}];
If[MemberQ[Keys[{opt}], "LearnXOrder"], $LearnXOrder = "LearnXOrder"/.{opt}];
If[MemberQ[Keys[{opt}], "TestXOrder"], $TestXOrder = "TestXOrder"/.{opt}];

PrintOptions[SetAMFOptions, $CTX];
];


Options[SetReductionOptions] = {"IBPReducer" -> "FiniteFlow+LiteRed", "BlackBoxRank" -> 3, "BlackBoxDot" -> 0, "DeleteBlackBoxDirectory" -> True};
SetReductionOptions[opt___]:=Block[{},
If[MemberQ[Keys[{opt}], "IBPReducer"], $IBPReducer = "IBPReducer"/.{opt}];
If[MemberQ[Keys[{opt}], "BlackBoxRank"], $BlackBoxRank = "BlackBoxRank"/.{opt}];
If[MemberQ[Keys[{opt}], "BlackBoxDot"], $BlackBoxDot = "BlackBoxDot"/.{opt}];
If[MemberQ[Keys[{opt}], "DeleteBlackBoxDirectory"], $DeleteBlackBoxDirectory = "DeleteBlackBoxDirectory"/.{opt}];

PrintOptions[SetReductionOptions, $CTX];
If[MemberQ[Keys[{opt}], "IBPReducer"], GetFile[FileNameJoin[{$Current, "ibp_interface", $IBPReducer, "interface.m"}]]];
];


PrintOptions[func_, ctx_]:=Print[func -> Thread[Keys[Options[func]] -> ToExpression[ctx<>"$"<>#&/@Keys[Options[func]]]]];


(* ::Subsubsection::Closed:: *)
(*general*)


Options[RunCommand] = {"log" -> False, Sequence@@Options[RunProcess]};
RunCommand[command: _String | _List, OptionsPattern[]] := Module[{opt, time, prop, fout, ferr,log,fp},
opt = #[[1]]->OptionValue@#[[1]]&/@Options[RunProcess];
log = OptionValue@"log";

{time, prop} = AbsoluteTiming[RunProcess[command, Sequence@@opt]];

If[log =!= False,
fp = OpenWrite[log <> ".out"];
WriteString[fp, prop["StandardOutput"]];
Close[fp];
fp = OpenWrite[log <> ".err"];
WriteString[fp, prop["StandardError"]];
Close[fp];
];

If[prop["ExitCode"]=!=0, Print["RunCommand: process failed."]; Abort[]];
time
];


GetFile[file_]:=If[!FileExistsQ[file],Print["error. file not found: " <> file];Abort[],Get[file]];
DeleteDir[dir_]:=If[DirectoryQ[dir],DeleteDirectory[dir,DeleteContents->True]];
CreateDir[dir_]:=If[!DirectoryQ[dir],CreateDirectory[dir]];


ToStringInput[exp_]:=ToString[exp,InputForm];
StringToTemplate[list_]:=StringTemplate[StringJoin[Riffle[list,"\n\n\n"]]];


SameSetQ[set1_,set2_]:=SubsetQ[set1,set2] && SubsetQ[set2,set1];


DynamicPartition[l_,p_]:=MapThread[l[[#;;#2]]&,{{0}~Join~Most@#+1,#}&@Accumulate@p];


MaximalGroup[matrix_]:= Flatten[FirstPosition[#,1]&/@Select[RowReduce[Transpose@matrix], !AllTrue[#, #===0&]&]];


(* ::Subsubsection::Closed:: *)
(*integral family*)


ToJ[integral_]:=Symbol["j"][Family,Sequence@@integral];
FromJ[jint_]:=List@@jint[[2;;]];


JSector[jint_]:=ToJ[If[#<=0,0,1]&/@FromJ[jint]];


GetTopSector[jints_]:=If[Max[#]>0, _, 0]&/@Transpose[FromJ/@jints];
GetTopPosition[jints_]:=Flatten@Position[GetTopSector[jints], _?(#===_&)];


JProp[jint_]:=Length@Select[FromJ[jint],#>0&];
JDot[jint_]:=Total@Select[FromJ[jint]-1,#>0&];
JRank[jint_]:=-Total@Select[FromJ[jint],#<0&];


IntegralWeight[jint_]:={-JProp[jint], -JDot[jint], -JRank[jint], Min[FromJ[jint]], jint};
SortIntegrals[jints_]:=SortBy[jints, IntegralWeight];


ToSquare[prop_]:=Module[{exp,loop,coe,mom,mass},
exp = Exponent[prop,Loop];
loop = Pick[Loop,exp,2][[1]];
coe = Coefficient[prop,loop,{2,1,0}];
If[coe[[1]]===0, Print["error: non canonical denominator."]; Abort[]];
{mom, mass} = Expand[Expand[{Sqrt[coe[[1]]]loop+coe[[2]]/(2*Sqrt[coe[[1]]]),coe[[3]]-Power[coe[[2]],2]/(4*coe[[1]])}]/.SPToSTU];
If[!FreeQ[mass, Loop], Print["error: cannot make a squared denominator."]; Abort[]];
{mom, mass}
];
ToSquareAll[proplist_]:=Transpose[ToSquare/@proplist];


SPList:=Join[DeleteDuplicates[Join@@Outer[Times, Loop, Loop]], Join@@Outer[Times, Loop, IndepLeg]];
SPListSymbol:=Symbol/@("SP"<>ToStringInput@#&/@Range[Length@SPList]);
DListSymbol:=Symbol/@("D"<>ToStringInput@#&/@Range[Length@SPList]);


GetPropagatorMatrix[prop_, splist_]:=Coefficient[#, splist]&/@prop;


CheckCompleteness[]:=Block[{rank},
rank = MatrixRank@GetPropagatorMatrix[Propagator, SPList];
If[rank < Length[SPList], Print["error: Propagator input is not complete."]; Abort[]];
];


ToComplete[de_]:=Module[{pde,all,index},
pde = Power[Join[DeleteDuplicates[Join@@Outer[Plus,Loop,Loop]/.(2a_:>a)],Join@@Outer[Plus,Loop,IndepLeg]],2];
all = Expand@Join[de, pde]/.SPToSTU/.Thread[SPList->SPListSymbol];
index = MaximalGroup[GetPropagatorMatrix[all, SPListSymbol]];
all[[index]]
];


SPListRule[complete_]:=Solve[Thread[complete==DListSymbol],SPListSymbol][[1]];


FeynmanPara[n_]:=Symbol/@("x"<>ToStringInput@#&/@Range[n]);


EvaluateABC[denominator_]:=Module[{n,l,e,momentum,A,B,C,x,Ax,Bx,Cx},
n = Length@denominator;
l = Length@Loop;
e = Length@IndepLeg;
momentum = Join[Loop, IndepLeg];
Table[
A[i]=Table[Which[j==k,Coefficient[denominator[[i]]//Expand,Loop[[j]]^2],True,1/2 Coefficient[denominator[[i]]//Expand,Loop[[j]]Loop[[k]]]],{j,l},{k,l}];
B[i]=Table[-1/2 Coefficient[denominator[[i]]//Expand,Loop[[j]]IndepLeg[[k]]],{j,l},{k,e}] . IndepLeg;
C[i]=denominator[[i]]/.Thread[Loop->ConstantArray[0,l]],{i,n}];
Ax = Total[FeynmanPara[n]Array[A,n]];
Bx = Total[FeynmanPara[n]Array[B,n]];
Cx = Total[FeynmanPara[n]Array[C,n]];
{Ax,Bx,Cx}
];


EvaluateUF[denominator_]:=Module[{Ax,Bx,Cx,u,f,f0},
{Ax,Bx,Cx} = EvaluateABC[denominator];
u = Expand[Det[Ax]];
f0 = -ToSquareAll[denominator][[2]] . FeynmanPara[Length[denominator]];
f = Expand[Together[Expand[u(- Cx+ Bx . Inverse[Ax] . Bx)]/.SPToSTU]-u*f0];
{u,f,f0}
];


(* ::Subsubsection::Closed:: *)
(*scheme for eta*)


AnalyzeComponent[u_,f_,massterm_]:=Module[{var,loopnum,mass,fterms,vactest,vacQ},
var = Sort@Variables[u];
loopnum = CoefficientRules[u, var][[1,1]]//Total;
mass = Coefficient[massterm, var];
fterms = If[Head[#]===Plus, List@@#, {#}]&@Expand[f];
vactest = Table[If[Head@fterms[[i]]=!=Times, True, Length@Intersection[List@@fterms[[i]], var] < loopnum+1], {i, Length@fterms}];
vacQ = And@@vactest;
{vacQ, loopnum, var, mass}
];


AnalyzeTopology[{u_,f_,massterm_},cutpara_]:=Module[{components,info},
components = If[Head[#]===Times, List@@#, {#}]&@Factor[u];
info = {#, Sequence@@AnalyzeComponent[#, f, massterm]}&/@components;
info = Sort[info, #1[[3]]>=#2[[3]]&];
info = Append[#, Intersection[cutpara, #[[4]]]]&/@info;
info
];


AllPossiblePosition[info_]:=Module[{u,vacQ,loopnum,var,mass,cutvar,subs,findloop,loops,findbranch,branches,getmass,pros,massivepros},
{u, vacQ, loopnum, var, mass, cutvar} = info;

subs = Times@@@Subsets[var, {loopnum-1}];
findloop[sub_]:=Sort[Select[If[Head[u]===Plus, List@@u, {u}]/sub, PolynomialQ]];
loops = DeleteDuplicates@Select[findloop/@subs, #=!={}&];
loops = Select[loops, Intersection[#, cutvar]==={}&];
loops = Sort[loops, Length@#1<=Length@#2&];

findbranch[v_]:=Sort[Complement[var, Variables[Coefficient[u, v, 1]]]];
branches = DeleteDuplicates[findbranch/@var];
branches = Select[branches, Intersection[#, cutvar]==={}&];
branches = Sort[branches, Length@#1<=Length@#2&];

pros = Sort[Complement[var, cutvar], Length[findbranch[#1]]>=Length[findbranch[#2]]&];

Table[getmass[var[[i]]] = mass[[i]], {i, Length@var}];
massivepros = Select[pros, getmass[#]=!=0&];
massivepros = Select[massivepros, !MemberQ[Variables[Values[SPToSTU]], getmass[#]]&];
massivepros = Sort[GatherBy[massivepros, getmass], Length@#1<=Length@#2&];

{loops, branches, pros, massivepros}
];


MassMode[{loops_,branches_,pros_,massivepros_}]:=Which[
massivepros=!={}, massivepros[[1]],
True, PropagatorMode[{loops, branches, pros, massivepros}]];


PropagatorMode[{loops_,branches_,pros_,massivepros_}]:=Which[
pros=!={}, {pros[[1]]},
True, Nothing[]];


LoopMode[{loops_,branches_,pros_,massivepros_}]:=Which[
loops=!={}, loops[[1]],
True, MassMode[{loops, branches, pros, massivepros}]];


BranchMode[{loops_,branches_,pros_,massivepros_}]:=Which[
branches=!={}, branches[[1]],
True, MassMode[{loops, branches, pros, massivepros}]];


AllMode[{loops_,branches_,pros_,massivepros_}]:=Which[
pros=!={}, pros,
True, Nothing[]];


AMFCandidate[info_, modefunc_]:=Module[{u,vacQ,loopnum,var,mass,cutvar,loops,branches,pros,massivepros},
{u, vacQ, loopnum, var, mass, cutvar} = info;
{loops, branches, pros, massivepros} = AllPossiblePosition[info];

Which[
!(cutvar === {} && vacQ === True), 
modefunc[{loops, branches, pros, massivepros}],

!(Count[mass,1]===1 && Count[mass,0]===Length@mass-1),
branches[[1]],

True,
Nothing[]
]
];


AMFPosition[topposi_, modefunc_]:=Module[{u,f,massterm,cutpara,info,candidates,etac},
{u, f, massterm} = EvaluateUF[Propagator[[topposi]]];
cutpara = Pick[FeynmanPara[Length[topposi]], Cut[[topposi]], 1];
info = AnalyzeTopology[{u, f, massterm}, cutpara];
candidates = AMFCandidate[#, modefunc]&/@info;
etac = ConstantArray[0, Length[Propagator]];
If[candidates=!={}, etac[[topposi]] = etac[[topposi]] - Coefficient[Total[candidates[[1]]], FeynmanPara[Length@topposi]]];
etac
];


(* ::Subsubsection::Closed:: *)
(*integration regions*)


BranchToLoop[candidate_]:=If[Det@#===0, $Failed, Thread[Loop->Inverse[#] . Loop]]&@Normal[CoefficientArrays[candidate, Loop]][[2]];


BranchScale[branch_, scale_]:=Table[If[And@@(FreeQ[branch[[i]], #]&/@Pick[Loop, scale, 1]), 0, 1], {i, Length@branch}];


FindAllRegion[topposi_]:=Module[{branch0,branch,cutbranch,cutposi,trans,patt,regions},
branch0 = ToSquareAll[Propagator][[1]]/.Thread[IndepLeg -> 0];
branch = DeleteDuplicates[branch0[[topposi]]];
cutbranch = Pick[branch0, Cut, 1];
cutposi = Flatten@Table[Position[Expand[branch-cutbranch[[i]]], 0], {i, Length@cutbranch}];
trans = Select[BranchToLoop/@Subsets[branch, {Length@Loop}], #=!=$Failed&];
patt = Tuples[{0, 1}, Length@Loop];
regions = Join@@Table[{trans[[i]], patt[[j]], BranchScale[branch/.trans[[i]], patt[[j]]]}, {i, Length@trans}, {j, Length@patt}];
regions = GatherBy[regions, Last][[All, 1]];
regions = Select[regions, AllTrue[#[[-1, cutposi]], #===0&]&][[All, ;;2]];
Print["All possible integration regions near the infinity" -> Length[regions]];
regions
];


RegionRule[patt_]:=Thread[Loop->Power[et, patt/2]Loop];


RegionPower[integrals_, region_]:=Module[{trans, scale, fullde, factor, powers, p, behavior, beh},
{trans, scale} = region;
fullde = Expand[Propagator/.trans/.RegionRule[scale]];
factor = If[FreeQ[#, et], 1, et]&/@fullde;
powers = p/@Range[Length@Propagator];
behavior = Expand[(2-ep)Total[scale]-Total@Pick[powers, factor, et]];
beh[mi_]:=behavior/.Thread[powers -> FromJ[mi]];
beh/@integrals
];


(* ::Subsubsection::Closed:: *)
(*boundary integrals*)


FactorSum[exp_Plus]:=Module[{gcd},
gcd = PolynomialGCD@@exp;
{gcd, Plus@@(Factor[List@@exp/gcd])}
];


Attributes[SimplifyIntegrand] = {Listable};
SimplifyIntegrand[int_]:=Module[{factors,sums,others,factorsum},
factors = If[Head[int]===Times, List@@int, {int}];
sums = Select[factors, Head[#]===Plus&];
others = Times@@Select[factors, Head[#]=!=Plus&];
factorsum = FactorSum/@sums;
Factor[Times@@factorsum[[All,1]]*others]*Times@@factorsum[[All,2]]
];


BoundaryIntegrands[integrals_,border_,region_]:=Module[{trans,scale,fullde,factor,expde,completede,sptoD,structure,rules,x,rulex,rules0,powers,p,integrand,behavior,int,integrands},
{trans, scale} = region;
fullde = Expand[Propagator/.trans/.RegionRule[scale]];
factor = If[FreeQ[#,et], 1, et]&/@fullde;
fullde = Expand[fullde/factor]/.SPToSTU/.Thread[SPList->SPListSymbol];
expde = Coefficient[fullde, et, 0];
completede = ToComplete[expde[[GetTopPosition[integrals]]]];
sptoD = SPListRule[completede];
fullde = Expand[fullde/.sptoD];
expde = Expand[expde/.sptoD];

structure = Coefficient[#, et, {0, -1/2, -1}]&/@fullde;
rules = Thread[Flatten[Table[x[i, j], {i, Length@expde}, {j, 3}]] -> Flatten[structure]];
rulex = Flatten[If[Length@#===1, {}, Thread[#[[2;;]] -> #[[1]]]]&/@(Keys/@GatherBy[rules, Values])];
rules0 = Select[rules, #[[2]]===0&];

powers = p/@Range[Length@expde];
integrand = Times@@Table[Power[x[i, 1]+x[i, 2]Power[et, -1/2]+x[i, 3]/et, -p[i]], {i, Length@expde}]/.rules0/.rulex;
integrand = Together[SeriesCoefficient[integrand, {et, Infinity, #}]&/@Range[0, Max[border]]];
integrand = integrand/.rules;

int[k_]:=integrand[[;;border[[k]]+1]]/.Thread[powers -> FromJ[integrals[[k]]]];
integrands = int/@Range[Length[integrals]];

{completede, SimplifyIntegrand[integrands]}
];


ApartRationals[rationals_]:=Module[{apart},
apart[rat_List,var_]:=Module[{num,de,apartde},
num = Numerator@rat;
de = Denominator@rat;
apartde = Apart[1/de, var];
Flatten[num(If[Head@#===Plus, List@@#, {#}]&/@apartde)]
];
Fold[apart, {#}, DListSymbol]&/@rationals
];


LaportaIntegrals[term_]:=Module[{ruled},
ruled = CoefficientRules[term//Denominator, DListSymbol];
If[Length@ruled=!=1, Print["error: denominator is not a monomial of D's."]; Abort[]];
ruled[[1,1]]-#[[1]]->#[[2]]/ruled[[1,2]]&/@CoefficientRules[term//Numerator, DListSymbol]
];


BoundaryIntegrals[completede_,integrands_]:=Module[{finddiff,analyze,familyde,partition,integrands2,apartdes,family,familyrule,families,integrals},
finddiff[list_,di_]:=Module[{tmp},
tmp = Cases[list, Plus[di, a_]:>a];
If[tmp==={}, 0, tmp[[1]]]
];

analyze[term_]:=Module[{factors},
factors = FactorList[Denominator[term]][[All,1]];
finddiff[factors, #]&/@DListSymbol
];

familyde[fam_]:=ReplaceAll[completede,Thread[SPListSymbol->SPList]] + fam;

partition = Length/@integrands;
integrands2 = Join@@integrands;
apartdes = ApartRationals[1/Denominator[integrands2]];
apartdes = Together[Table[Plus@@@GatherBy[apartdes[[i]], analyze], {i, Length@apartdes}]];
integrands2 = Numerator[integrands2]*apartdes;

Table[
family = analyze[integrands2[[i, j]]];
familyrule = Thread[DListSymbol->DListSymbol-family];
integrands2[[i, j]] = {family, LaportaIntegrals[integrands2[[i, j]]/.familyrule]}, 
{i, Length@integrands2}, {j, Length@integrands2[[i]]}];

families = DeleteDuplicates[Join@@integrands2[[All, All, 1]]];
integrals[i_, fam_]:={};
Table[integrals[i, integrands2[[i, j, 1]]] = integrands2[[i, j, 2]], {i, Length@integrands2}, {j, Length@integrands2[[i]]}];

Table[{familyde@families[[i]], DynamicPartition[integrals[#, families[[i]]]&/@Range[Length@integrands2], partition]}, {i, Length@families}]
];


ReduceBoundary[integrals_, border_, region_]:=Module[{boundary,prop,allintegrals,cutde,cut,masters,rules,f,table,str,coe},
boundary = BoundaryIntegrals@@BoundaryIntegrands[integrals, border, region];

Table[
prop = boundary[[i, 1]];
allintegrals = DeleteDuplicates[Keys/@Flatten[boundary[[i,2]],2]];
cutde = Pick[Propagator/.region[[1]], Cut, 1];
cut = If[MemberQ[Expand[#-cutde]/.SPToSTU, 0], 1, 0]&/@prop;
If[Count[cut, 1]=!=Count[Cut, 1], Print["error: eta may be imposed on cut denominators"]; Abort[]];

Block[{tmp}, 
tmp = {AMFlow["Propagator"], AMFlow["Cut"]};
AMFlow["Propagator"] = prop;
AMFlow["Cut"] = cut;
{masters, rules} = BlackBoxReduce[ToJ/@allintegrals, {}, "amflow_bc"];
AMFlow["Propagator"] = tmp[[1]];
AMFlow["Cut"] = tmp[[2]];
];

ClearAll[f];
f[___]:=ConstantArray[0, Length@masters];
Table[f[FromJ@rules[[k, 1]]] = rules[[k, 2]], {k, Length@rules}];

table = Table[
str = boundary[[i, 2, j, k]];
coe = Together[Total[f[#[[1]]]*#[[2]]&/@str]/.IBPRule];
If[coe===0, coe = ConstantArray[0, Length@masters]];
coe, {j, Length@boundary[[i,2]]}, {k,Length@boundary[[i,2,j]]}];

{prop, cut, FromJ/@masters, table}, {i, Length@boundary}]
];


(* ::Subsubsection::Closed:: *)
(*boundary master integrals*)


TopologyMI[{u0_, vacQ_, loopnum_, var_, mass_, cutvar_}]:=Which[
cutvar==={} && vacQ === True && Count[mass,1] === 1 && Count[mass,0] === Length@mass-1,
VacuumSymbol[loopnum, Length@var],

SameSetQ[cutvar, var] && Length@var === loopnum + 1 && Length@DeleteDuplicates@Select[mass, #=!=0&] <= 1,
PhaseSpaceSymbol[Length[var], Length[var] - Count[mass, 0]],

True, Print["TopologyMI: cannot identify component" -> {u0, vacQ, loopnum, var, mass, cutvar}]; Abort[]
];


Vacuum[1, 1] := -Gamma[-1 + ep];
Vacuum[2, 3] := -Gamma[1 - ep]^2*Gamma[ep]*Gamma[-1 + 2*ep]/Gamma[2 - ep];
Vacuum[3, 4] := Gamma[1 - ep]^3*Gamma[-1 + 2*ep]*Gamma[-2 + 3*ep]/Gamma[2 - ep];
Vacuum[3, 5] := -Gamma[2 - 3*ep]*Gamma[1 - ep]^4*Gamma[ep]^2*Gamma[-1 + 3*ep]/(Gamma[2 - 2*ep]^2*Gamma[2 - ep]);
Vacuum[4, 5] := -Gamma[1 - ep]^4*Gamma[-2 + 3*ep]*Gamma[-3 + 4*ep]/Gamma[2 - ep];
Vacuum[___] := (Print["error: undefined single-mass vacuum integral."]; Abort[];);


Omega[d_]:=2*Power[Pi,d/2]/Gamma[d/2];


(*PhaseSpace[n, 1, 1, s, msq] has a 2Q.pn on the numerator, where pn is the momentum of n-th (massless) particle, derived by Xiao Liu*)
(*PhaseSpace[n, 2, \[Nu], s, msq] has a (p1+p2)^\[Nu] on the numerator, where p1 and p2 are the momenta of first two (massive) particles, derived by Wei Tao*)
Attributes[PhaseSpace] = {Listable};
PhaseSpace[n_, 0, 0, s_, 0]:=(Omega[3-2ep]/(4Pi)^(3-2ep))^(n-1) (2Pi) s^(ep(1-n)+n-2) Gamma[2-2ep]^(n-2) Gamma[1-ep] Gamma[2-2ep]/Gamma[(n-1)(1-ep)]/Gamma[n(1-ep)];
PhaseSpace[n_, 1, 0, s_, msq_]:=(Omega[3-2ep]/(4Pi)^(3-2ep))^(n-1) (2Pi)(s-msq)^((n-1)(2-2ep)-1) s^((n-1)(ep-1)) Gamma[2-2ep]^(n-1)/Gamma[(n-1)(2-2ep)] Hypergeometric2F1[(n-2)(1-ep),(n-1)(1-ep),(n-1)(2-2ep),1-msq/s];
PhaseSpace[n_, 1, 1, s_, msq_]:=(Omega[3-2ep]/(4Pi)^(3-2ep))^(n-1) (2Pi)(s-msq)^((n-1)(2-2ep)) s^((n-1)(ep-1)) (Gamma[2-2ep]^(n-2) Gamma[3-2ep])/Gamma[(n-2)(2-2ep)+(3-2ep)] Hypergeometric2F1[(n-2)(1-ep),(n-1)(1-ep)+1,(n-1)(2-2ep)+1,1-msq/s];
PhaseSpace[n_, 2, \[Nu]_, s_, msq_]:=(2^(5-2 ep+2 (-2+ep) n) \[Pi]^(3-ep+(-2+ep) n) s^(-2+ep+n-ep n+\[Nu]) Gamma[1-ep]^(-1+n) Gamma[2-2 ep+\[Nu]] Gamma[1-ep+\[Nu]] HypergeometricPFQ[{-(1/2)+ep,1-n+ep n-\[Nu],2-ep-n+ep n-\[Nu]},{ep-\[Nu],-1+2 ep-\[Nu]},(4 msq)/s])/(Gamma[2-2 ep] Gamma[n-ep n+\[Nu]] Gamma[-1+ep+n-ep n+\[Nu]])+(2^(6-4 ep+2 (-2+ep) n+2 (1+\[Nu])) \[Pi]^(7/2-ep+(-2+ep) n) (msq/s)^(2-2 ep+\[Nu]) s^(-2+ep+n-ep n+\[Nu]) Gamma[1-ep]^(-2+n) Gamma[-1+ep] Gamma[-2+2 ep-\[Nu]] HypergeometricPFQ[{4-3 ep-n+ep n,3-2 ep-n+ep n,3/2-ep+\[Nu]},{2-ep,3-2 ep+\[Nu]},(4 msq)/s])/(Gamma[(1-ep) (-3+n)] Gamma[(1-ep) (-2+n)] Gamma[-(1/2)+ep-\[Nu]])+(2^(4-2 ep+2 (-2+ep) n+2 (1+\[Nu])) \[Pi]^(7/2-ep+(-2+ep) n) (msq/s)^(1-ep+\[Nu]) s^(-2+ep+n-ep n+\[Nu]) Gamma[1-ep]^(-1+n) Gamma[-1+ep-\[Nu]] HypergeometricPFQ[{3-2 ep-n+ep n,2-ep-n+ep n,1/2+\[Nu]},{ep,2-ep+\[Nu]},(4 msq)/s])/(Gamma[(1-ep) (-2+n)] Gamma[(1-ep) (-1+n)] Gamma[1/2-\[Nu]]);
PhaseSpace[___]:=(Print["error: undefined phase-sapce integration."]; Abort[];);


(*PhaseSpaceInternal[n, 1, k, s, msq]: power of the massive propagator raised to k+1*)
(*PhaseSpaceInternal[n, 2, k, s, msq]: power of one of the massive propagator raised to k+1*)
Attributes[PhaseSpaceInternal] = {Listable};
PhaseSpaceInternal[n_, 0, 0, s_, 0]:=PhaseSpace[n, 0, 0, s, 0];
PhaseSpaceInternal[2, 1, 0, s_, msq_]:=PhaseSpace[2, 1, 0, s, msq];
PhaseSpaceInternal[3, 1, 0, s_, msq_]:=PhaseSpace[3, 1, 0, s, msq];
PhaseSpaceInternal[3, 1, 1, s_, msq_]:=PhaseSpace[3, 1, {0, 1}, s, msq] . {-((-msq+2 ep msq-2 s+2 ep s)/(msq (msq-s))), (3 (-1+ep))/(msq (msq-s))};
PhaseSpaceInternal[4, 1, 0, s_, msq_]:=PhaseSpace[4, 1, 0, s, msq];
PhaseSpaceInternal[4, 1, 1, s_, msq_]:=PhaseSpace[4, 1, {0, 1}, s, msq] . {-((-2 msq+3 ep msq-3 s+3 ep s)/(msq (msq-s))), (6 (-1+ep))/(msq (msq-s))};
PhaseSpaceInternal[2, 2, 0, s_, msq_]:=PhaseSpace[2, 2, 0, s, msq];
PhaseSpaceInternal[3, 2, 0, s_, msq_]:=PhaseSpace[3, 2, 0, s, msq];
PhaseSpaceInternal[3, 2, 1, s_, msq_]:=PhaseSpace[3, 2, {0, 1}, s, msq] . {(2*msq - 4*ep*msq - s + ep*s)/(2*msq*(4*msq - s)), (-3*(-1 + ep))/(2*msq*(4*msq - s))};
PhaseSpaceInternal[4, 2, 0, s_, msq_]:=PhaseSpace[4, 2, 0, s, msq];
PhaseSpaceInternal[4, 2, 1, s_, msq_]:=PhaseSpace[4, 2, {0, 1, 2}, s, msq] . {(2*msq - 4*ep*msq + ep*s)/(2*msq*(4*msq - s)), (32*msq - 50*ep*msq + 20*ep^2*msq + 6*s - 7*ep*s + 2*ep^2*s)/(4*(-3 + 2*ep)*msq^2*(4*msq - s)), -((-4 + 3*ep)*(-5 + 4*ep))/(4*(-3 + 2*ep)*msq^2*(4*msq - s))};
PhaseSpaceInternal[4, 2, 2, s_, msq_]:=PhaseSpace[4, 2, {0, 1, 2}, s, msq] . {(120*msq^3 - 304*ep*msq^3 + 192*ep^2*msq^3 - 48*msq^2*s + 136*ep*msq^2*s - 80*ep^2*msq^2*s + 8*msq*s^2 - 20*ep*msq*s^2 + 4*ep^2*msq*s^2 + ep^2*s^3)/(4*msq^2*(4*msq - s)^2*s), (960*msq^3 - 2392*ep*msq^3 + 1984*ep^2*msq^3 - 544*ep^3*msq^3 + 56*msq^2*s - 332*ep*msq^2*s + 424*ep^2*msq^2*s - 160*ep^3*msq^2*s + 24*msq*s^2 - 68*ep*msq*s^2 + 42*ep^2*msq*s^2 - 4*ep^3*msq*s^2 + 6*ep*s^3 - 7*ep^2*s^3 + 2*ep^3*s^3)/(8*(-3 + 2*ep)*msq^3*(4*msq - s)^2*s), ((-4 + 3*ep)*(-5 + 4*ep)*(-12*msq^2 + 8*ep*msq^2 - 4*msq*s + 12*ep*msq*s - ep*s^2))/(8*(-3 + 2*ep)*msq^3*(4*msq - s)^2*s)};
PhaseSpaceInternal[___]:=(Print["error: undefined internal phase-sapce integration."]; Abort[];);


EvaluateBoundaryMI[prop_,cut_,mi_]:=Block[{posi,u,f,massterm,cutpara,info,integrals,cutcom,cutinfo,poly,s0,msq0,masterlist,corner,massposi,preferred,phase},
posi = GetTopPosition[{ToJ[mi]}];
{u, f, massterm} = EvaluateUF[prop[[posi]]];
cutpara = Pick[FeynmanPara[Length@posi], cut[[posi]], 1];
info = AnalyzeTopology[{u, f, massterm}, cutpara];
info = Select[info, #[[3]]>0&];
integrals = TopologyMI/@info;

cutcom = Select[integrals, Head[#]===PhaseSpaceSymbol&];
If[Length[cutcom]>1, Print["EvaluateBoundaryMI: too many cut components" -> cutcom]; Abort[]];
If[Length[cutcom]===0, If[SubsetQ[{0, 1}, mi],
Return[Times@@integrals/.{VacuumSymbol -> Vacuum}],
Print["EvaluateBoundaryMI: undefined vacuum master integrals" -> mi]; Abort[]]];

cutcom = cutcom[[1]];
cutinfo = Select[info, SameSetQ[#[[4]], #[[6]]]&][[1]];
poly = Factor[cutinfo[[1]] * f/u];
If[!PolynomialQ[poly, FeynmanPara[Length@posi]],
Print["EvaluateBoundaryMI: cannot decompose f polynomial" -> poly]; Abort[]];
s0 = -poly/.Thread[FeynmanPara[Length@posi] -> 1];
msq0 = If[#==={}, 0, #[[1]]]&@Select[cutinfo[[5]], #=!=0&];
If[SubsetQ[{0, 1}, mi], Return[Times@@integrals/.{VacuumSymbol -> Vacuum, cutcom -> PhaseSpaceInternal[Sequence@@cutcom, 0, s0, msq0]}/.IBPRule]];

masterlist = Which[
cutcom[[1]]===4 && cutcom[[2]]===2, {0, 1, 2},
cutcom[[1]]===2 || cutcom[[2]]===0, {0},
True, Range[0, 1]];
corner = Total[UnitVector[Length[prop], #]&/@posi];
massposi = Flatten@Position[ToSquareAll[prop][[2]], msq0];
preferred = ToJ[corner + #*UnitVector[Length[prop], Intersection[massposi, posi][[1]]]]&/@masterlist;

phase = Block[{tmp, masters, rules}, 
tmp = {AMFlow["Propagator"], AMFlow["Cut"]};
AMFlow["Propagator"] = prop;
AMFlow["Cut"] = cut;
{masters, rules} = BlackBoxReduce[Join[{ToJ[mi]}, preferred], preferred, "amflow_bcmi"];
AMFlow["Propagator"] = tmp[[1]];
AMFlow["Cut"] = tmp[[2]];
If[!SubsetQ[preferred, masters], Print["EvaluateBoundaryMI: cannot reduce to preferred masters."]; Abort[]];
ToJ[mi]/.Thread[Keys[rules] -> Values[rules] . masters]/.Thread[preferred -> PhaseSpaceInternal[Sequence@@cutcom, masterlist, s0, msq0]]/.IBPRule
];

Times@@integrals/.{VacuumSymbol -> Vacuum, cutcom -> phase}
];


(* ::Subsection::Closed:: *)
(*auxiliary mass flow*)


(* ::Subsubsection::Closed:: *)
(*differential equations*)


AMFDifferentialEquation[preferred_, sysid_]:=Put[BlackBoxDiffeq[preferred, {et}, "amflow_"<>ToStringInput[sysid]<>"_diffeq"], FileNameJoin[{SystemDirectory[sysid], "diffeq"}]];


GetAMFDifferentialEquation[sysid_]:=GetFile[FileNameJoin[{SystemDirectory[sysid], "diffeq"}]];


(* ::Subsubsection::Closed:: *)
(*boundary conditions*)


AMFBoundaryOrder[sysid_]:=Module[{name,template,rule},
name = FileNameJoin[{SystemDirectory[sysid], "bc/border"}];
template = StringToTemplate[{
"If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName//SetDirectory;
Get[`desolver`];
SetDefaultOptions[];
SetExpansionOptions[\"ExtraXOrder\" -> `exorder`];
If[!FileExistsQ[\"../diffeq\"], Print[\"error: diffeq not found.\"]; Abort[]];
{masters, variables, diffeq} = Get[\"../diffeq\"];
powers = Get[\"powers\"];",
"epsrule = {eps \[Rule] 10^-4};
deinf = Together[-Power[eta,-2](diffeq[[1]]/.epsrule/.eta -> 1/eta)];
powers = -powers/.epsrule;
orders = DetermineBoundaryOrder[deinf, #]&/@powers;
porders = If[#<0, 0, #]&/@Max/@Transpose[orders];",
"Put[porders, \"border\"];
Quit[];"}];
rule = <|"desolver" -> ToStringInput[$DESolverPath], "exorder" -> ToStringInput[$ExtraXOrder]|>;
FileTemplateApply[template, rule, name<>".wl"];
RunCommand[{$WolframPath, "-noprompt", "-script", name<>".wl"}, "log" -> name<>".log"]
];


GetAMFBoundaryOrder[sysid_]:=GetFile[FileNameJoin[{SystemDirectory[sysid], "bc/border"}]];


AMFBoundaryCondition[sysid_]:=Module[{time1,dir,demi,regions,powers,border,reduce,boundaries,time2},
time1 = AbsoluteTime[];
dir = FileNameJoin[{SystemDirectory[sysid], "bc"}];
CreateDir[dir];

demi = GetAMFDifferentialEquation[sysid][[1]];
regions = FindAllRegion[GetTopPosition[demi]];
powers = RegionPower[demi, #]&/@regions;
Put[powers, FileNameJoin[{dir, "powers"}]];
AMFBoundaryOrder[sysid];
border = GetAMFBoundaryOrder[sysid];

Table[
Print["region "<>ToStringInput[i] -> Thread[Keys[regions[[i, 1]]] -> (Values[regions[[i,1]]]/.RegionRule[regions[[i,2]]])]];
reduce[i] = ReduceBoundary[demi, border, regions[[i]]];
Put[reduce[i], FileNameJoin[{dir, "r"<>ToStringInput[i]}]], {i, Length[regions]}];

boundaries = reduce/@Range[Length[regions]];
boundaries = Join@@Table[{powers[[i]], boundaries[[i, j]]}, {i, Length@powers}, {j, Length@boundaries[[i]]}];
boundaries = Select[boundaries, #[[2,3]]=!={}&];
Put[boundaries, FileNameJoin@{dir, "all"}];
time2 = AbsoluteTime[];
Print[StringTemplate["Boundary integrals reduced in `1`s."][ToStringInput[Ceiling[time2-time1]]]];
];


GetAMFBoundaryCondition[sysid_]:=GetFile[FileNameJoin[{SystemDirectory[sysid], "bc/all"}]];


(* ::Subsubsection::Closed:: *)
(*direction*)


AMFDirection[direction_String, sysid_]:=Put[direction, FileNameJoin[{SystemDirectory[sysid], "direction"}]];


GetAMFDirection[sysid_]:=GetFile[FileNameJoin[{SystemDirectory[sysid], "direction"}]];


(* ::Subsubsection::Closed:: *)
(*set up*)


SystemDirectory[sysid_]:=FileNameJoin[{$AMFDirectory, ToStringInput[sysid]}];


AMFSystem[etac_, preferred_, direction_, sysid_]:=Block[{},
CreateDir[SystemDirectory[sysid]];
AMFlow["Propagator"] = AMFlow["Propagator"] + et*etac;
AMFDifferentialEquation[preferred, sysid];
AMFBoundaryCondition[sysid];
AMFDirection[direction, sysid];
AMFlow["Propagator"] = AMFlow["Propagator"] - et*etac;
];


GetNextSystemID[]:=Module[{i = 1}, While[DirectoryQ[SystemDirectory[i]], i++]; i];


AMFAllSystem[preferred_]:=Block[{etac,currentid,time1,time2,boundary,subid,id},
If[!MemberQ[{"MassMode", "PropagatorMode", "BranchMode", "LoopMode", "AllMode"}, $AMFMode], 
Print["AMFAllSystem: undefined AMFMode, use default mode instead."];
$AMFMode = "AMFMode"/.Options[SetAMFOptions]];
If[preferred==={}, Print["AMFAllSystem: no preferred masters input."]; Abort[]];
etac = AMFPosition[GetTopPosition[preferred], ToExpression[$AMFMode]];
If[AllTrue[etac, #===0&], Return[0]];

currentid = GetNextSystemID[];
Print["----------"];
Print["AMFAllSystem: current system id" -> currentid];
time1 = AbsoluteTime[];
AMFSystem[etac, preferred, "NegIm", currentid];
time2 = AbsoluteTime[];
Print[StringTemplate["AMFAllSystem: system set up in `1`s."][ToStringInput[Ceiling[time2-time1]]]];

boundary = GetAMFBoundaryCondition[currentid];
subid = {};
Table[id = Block[{tmp,id0}, 
tmp = {AMFlow["Propagator"], AMFlow["Cut"]};
AMFlow["Propagator"] = boundary[[i,2,1]];
AMFlow["Cut"] = boundary[[i,2,2]];
id0 = AMFAllSystem[ToJ/@boundary[[i,2,3]]];
AMFlow["Propagator"] = tmp[[1]];
AMFlow["Cut"] = tmp[[2]];
id0];
AppendTo[subid, id], {i, Length@boundary}];
Put[subid, FileNameJoin[{SystemDirectory[currentid], "bc/sub_id"}]];

currentid
];


GetSubSystemID[sysid_]:=GetFile[FileNameJoin[{SystemDirectory[sysid], "bc/sub_id"}]];


(* ::Subsubsection::Closed:: *)
(*solve*)


AMFSolution[sysid_]:=Module[{name,template,rule},
name = FileNameJoin[{SystemDirectory[sysid], "nsol/solve"}];
template = StringToTemplate[{
"If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName//SetDirectory;
Get[`desolver`];
{masters, variables, diffeq} = Get[\"../diffeq\"];
boundary = Get[\"../bc/all\"];
direction = Get[\"../direction\"];
boundaryMI = Get[\"boundarymi\"];",
"sol[n_]:=Module[{epsrule, evaluate, tobcs, bmi, de, bc},
SetDefaultOptions[];
SetGlobalOptions[\"WorkingPre\" -> `wkpre`, \"ChopPre\" -> `cppre`];
SetExpansionOptions[\"XOrder\" -> `xorder`, \"ExtraXOrder\" -> `exorder`, \"LearnXOrder\" -> `lorder`, \"TestXOrder\" -> `torder`];
SetRunningOptions[\"RunDirection\" -> direction];
evaluate[tab_,list_]:=Map[#.list&,tab/.epsrule,{2}];
tobcs[beh_,tab_]:=MapThread[Thread[#1-Range[0,Length@#2-1]->#2]& ,{beh/.epsrule,tab}];
epsrule = {eps -> boundaryMI[[n,1]]};
bmi = Map[N[#, $MinPrecision]&, boundaryMI[[n,2]], {2}];
de = Together[diffeq[[1]]/.epsrule];
bc = MapThread[tobcs[#1, evaluate[#2, #3]]&, {boundary[[All,1]], boundary[[All,2,-1]], bmi}];
bc = Join@@@Transpose[bc];
AMFlow[de, bc]];",
"LaunchKernels[`kernel`];
results = ParallelTable[sol[i], {i, Length[boundaryMI]}, DistributedContexts -> All];
CloseKernels[];",
"Put[Thread[masters -> Transpose[results]], \"sol\"];",
"Quit[];"}];

rule = <|
"desolver" -> ToStringInput[$DESolverPath],
"wkpre" -> ToStringInput[$WorkingPre],
"cppre" -> ToStringInput[$ChopPre],
"xorder" -> ToStringInput[$XOrder],
"exorder" -> ToStringInput[$ExtraXOrder],
"lorder" -> ToStringInput[$LearnXOrder],
"torder" -> ToStringInput[$TestXOrder],
"kernel" -> ToStringInput[NThread]
|>;

FileTemplateApply[template, rule, name<>".wl"];
RunCommand[{$WolframPath, "-noprompt", "-script", name<>".wl"}, "log"->name<>".log"]
];


GetAMFSolution[sysid_]:=GetFile[FileNameJoin[{SystemDirectory[sysid], "nsol/sol"}]];


AMFBoundaryMI[nbmi_, sysid_]:=Put[nbmi, FileNameJoin[{SystemDirectory[sysid], "nsol/boundarymi"}]];


GetAMFBoundaryMI[sysid_]:=Get[FileNameJoin[{SystemDirectory[sysid], "nsol/boundarymi"}]];


AMFAllSolution[eplist_, currentid_]:=Block[{boundary,subid,mivalue,jmis,rule,num,bmi,nbmi,time1,time2},
If[currentid===0, Print["AMFAllSolution: master integrals of this system are too simple."]; Abort[]];
CreateDir[FileNameJoin[{SystemDirectory[currentid], "nsol"}]];

boundary = GetAMFBoundaryCondition[currentid];
subid = GetSubSystemID[currentid];
mivalue = {};
Table[
If[subid[[i]]=!=0,
jmis = ToJ/@boundary[[i,2,3]];
rule = AMFAllSolution[eplist, subid[[i]]];
If[!SubsetQ[Keys[rule], jmis], Print["AMFAllSolution: some boundary MIs are not solved yet."]; Abort[]];
num = jmis/.rule,
bmi = EvaluateBoundaryMI[boundary[[i,2,1]], boundary[[i,2,2]], #]&/@boundary[[i,2,3]];
num = Transpose@Table[bmi/.ep->eplist[[k]], {k, Length@eplist}]];
AppendTo[mivalue, num], {i, Length@boundary}];
nbmi = Table[eplist[[i]] -> mivalue[[All,All,i]], {i, Length@eplist}];
AMFBoundaryMI[nbmi, currentid];

Print["----------"];
Print["AMFAllSolution: current system id" -> currentid];
time1 = AbsoluteTime[];
AMFSolution[currentid];
time2 = AbsoluteTime[];
Print[StringTemplate["AMFAllSolution: system solved in `1`s."][ToStringInput[Ceiling[time2-time1]]]];
GetAMFSolution[currentid]
];


(* ::Subsection::Closed:: *)
(*black-box functions*)


CacheDirectory[key_]:=FileNameJoin[{If[$FrontEnd===Null, $InputFileName, NotebookFileName[]]//DirectoryName, "cache", ToStringInput[Family]<>"_"<>key}];


BlackBoxReduce[jints_, jpreferred_, key_:"reduce"]:=Block[{dir,top,rank,dot,res},
If[jints === {}, Return[{{}, {}}]];
dir = CacheDirectory[key];
top = GetTopSector[Join[jints, jpreferred]];
rank = Max[$BlackBoxRank, JRank/@Join[jints, jpreferred]];
dot = Max[$BlackBoxDot, JDot/@Join[jints, jpreferred]];
IBPSystem[top, rank, dot, jpreferred, dir];
res = AnalyticReduction[jints];
If[$DeleteBlackBoxDirectory===True, DeleteDir[dir]];
res
];


BlackBoxDiffeq[jpreferred_, vars_, key_:"diffeq"]:=Block[{dir,top,rank,dot,res},
If[jpreferred === {}, Print["BlackBoxDiffeq: no preferred masters input."]; Abort[]];
dir = CacheDirectory[key];
top = GetTopSector[jpreferred];
rank = Max[$BlackBoxRank, JRank/@jpreferred];
dot = Max[$BlackBoxDot, JDot/@jpreferred+1];
IBPSystem[top, rank, dot, jpreferred, dir];
res = DifferentialEquation[vars];
If[$DeleteBlackBoxDirectory===True, DeleteDir[dir]];
res
];


BlackBoxAMFlow[jpreferred_, epslist_, key_:"amflow"]:=Block[{$AMFDirectory,sysid,sol},
$AMFDirectory = CacheDirectory[key];
sysid = AMFAllSystem[jpreferred];
sol = AMFAllSolution[epslist, sysid];
If[$DeleteBlackBoxDirectory===True, DeleteDir[$AMFDirectory]];
sol
];


FitEps[epslist_, vlist_, leading_]:=Fit[Transpose[{epslist, vlist}], Power[ep, leading+Range[0, Length@epslist-1]], ep];


SolveIntegrals[jints_, goal_, order_]:=Block[{time1,masters,rules,number,eps0,epslist,singlepre,$WorkingPre,$XOrder,sol,time2},
Print["SolveIntegrals start."];
time1 = AbsoluteTime[];
{masters, rules} = BlackBoxReduce[jints, {}, "solveint_reduce"];
Print["SolveIntegrals: master integrals" -> masters];
Print["SolveIntegrals: number of master integrals" -> Length[masters]];
If[masters==={}, Return[{}]];

number = 2*order+2;
eps0 = Power[10, -goal/order];
eps0 = Rationalize[N[eps0], eps0/100];
If[number>100, Print["SolveIntegrals: the given order is too large to evaluate."]; Abort[]];
epslist = eps0 + Range[number] * eps0/100;
Print["SolveIntegrals: integrals will be evaluated at these eps values" -> epslist];

singlepre = Max[3*goal, 30];
$WorkingPre = Ceiling[2*singlepre];
$XOrder = 4*singlepre;
Print["SolveIntegrals: working precision and truncated order" -> {$WorkingPre, $XOrder}];

sol = BlackBoxAMFlow[masters, epslist, "solveint_amflow"];
If[!SubsetQ[Keys[sol], masters], Print["SolveIntegrals: some master integrals have not been solved yet."]; Abort[]];
sol = Transpose[masters/.sol];

sol = Block[{$MinPrecision = $WorkingPre, $MaxPrecision = $WorkingPre, leading, jintsvalue},
leading = -2*Length[Loop];
jintsvalue = Transpose@Table[(Values[rules]/.ep -> epslist[[i]]) . sol[[i]], {i, Length[epslist]}];
jintsvalue = FitEps[epslist, #, leading]&/@jintsvalue;
Chop[Series[#, {ep, 0, leading + order}]&/@jintsvalue//Normal, 10^-$ChopPre]];

time2 = AbsoluteTime[];
Print[StringTemplate["SolveIntegrals finished in `1`s."][ToStringInput[Ceiling[time2-time1]]]];
Thread[Keys[rules] -> N[sol, goal]]
];


(* ::Subsection::Closed:: *)
(*End*)


InitializePackage[];


End[];


EndPackage[];
