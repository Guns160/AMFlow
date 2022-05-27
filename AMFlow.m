(* ::Package:: *)

(* ::Subsection::Closed:: *)
(*begin*)


BeginPackage["AMFlow`"];


(*ibp-interface functions, should be defined in ibp_interface/REDUCER/interface.m*)
SetReducerOptions::usage = "SetReducerOptions[opt] sets options for current ibp reducer.";
IBPSystem::usage = "IBPSystem[top,rank,dot,preferred,complexmode,dir] sets up ibp system, nothing returned.";
AnalyticReduction::usage = "AnalyticReduction[target] reduces target integrals, a doublet {masters, rules} is returned.";
DifferentialEquation::usage = "DifferentialEquation[inv] sets up the differential equations of master integrals with respect to invariants, a triplet {master, inv, diffeq} is returned.";


AMFlowInfo::usage = "AMFlowInfo[key] returns the global object associated with key used during auxiliary mass flow.";
DefinedKeyWords::usage = "DefinedKeyWords[] returns currently defined keywords of AMFlowInfo.";
ExtractGlobalVariables::usage = "ExtractGlobalVariables[] extracts currently defined global variables.";
DefineGlobalVariables::usage = "DefineGlobalVariables[config] defines global variables from config.";
UnsetGlobalVariables::usage = "UnsetGlobalVariables[keys] unsets global variables with keys.";
SaveGlobalVariables::usage = "SaveGlobalVariables[n] saves currently defined global variables with id=n.";
LoadGlobalVariables::usage = "LoadGlobalVariables[n] loads global variables with id=n.";
PrintGlobalVariables::usage = "PrintGlobalVariables[] prints current global variables.";
InitializePackage::usage = "InitializePackage[] initializes the package.";
SetAMFOptions::usage = "SetAMFOptions[opt] sets auxiliary mass flow options.";
SetReductionOptions::usage = "SetReductionOptions[opt] sets reduction options.";
PrintOptions::usage = "PrintOptions[func, ctx] prints options for a function.";


RunCommand::usage = "RunCommand[command] executes the command in a new shell.";
GetFile::usage = "GetFile[file] gets mathematica readable file.";
PutFile::usage = "PutFile[exp, fule] puts exp to file.";
CreateDir::usage = "CreateDir[dir] creates the directory.";
DeleteDir::usage = "DeleteDir[dir] deletes the directory completely.";
ToStringInput::usage = "ToStringInput[exp] transforms exp to string with InputForm.";
StringToTemplate::usage = "StringToTemplate[stringlist] transforms a list of string into a string template.";
SameSetQ::usage = "SameSetQ[set1, set2] tests whether the two sets are the same.";
DynamicPartition::usage = "DynamicPartition[list, part] divides the list into several parts with different length according to part.";
MaximalGroup::usage = "MaximalGroup[matrix] gives the maximal independent set of row vectors.";
MinusString::usage = "MinusString[n] returns the string with n copies of minus sign -.";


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
GenerateSquare::usage = "GenerateSquare[prop, symbol] transforms a linear propagator like l.p+m to l^2+(l.p+m)/symbol.";
SPList::usage = "a list of complete scalar products construced by loop momenta and external legs.";
SPListSymbol::usage = "a list of symbol, {SP1, SP2, ...}.";
DListSymbol::usage = "a list of symbol, {D1, D2, ...}.";
GetPropagatorMatrix::usage = "GetPropagatorMatrix[prop, splist] returns the coefficient matrix of prop in terms of splist.";
CheckCompleteness::usage = "CheckCompleteness[] checks the completeness of Propagator.";
ToComplete::usage = "ToComplete[de] generates a complete set of denominators in terms of SPListSymbol.";
ToCompleteExplicit::usage = "ToCompleteExplicit[de] generates a complete set of denominators.";
SPListRule::usage = "SPListRule[de] solves SPListSymbol in terms of DListSymbol.";
FeynmanPara::usage = "FeynmanPara[n] returns {x1, x2, ..., xn}.";
EvaluateABC::usage = "EvaluateABC[deno] returns ingredients for computation of graph polynomial.";
EvaluateUF::usage = "EvaluateUF[deno] returns graph polynomial U, F0 and mass term.";
AnalyzeComponent::usage = "AnalyzeComponent[u, f, massterm] gives basic information of the component.";
AnalyzeTopology::usage = "AnalyzeTopology[{u, f, massterm}, {cutpara, presrule}] gives the basic information of the topology.";
FactorizeFamily::usage = "FactorizeFamily[deno, intpatts] factorizes the integral family specified by deno.";
PrescriptionOfLoop::usage = "PrescriptionOfLoop[loop] returns the prescription of loop momentum, will be one of 1, -1, or 0.";
PrescriptionOf::usage = "PrescriptionOf[prop] returns the prespription of the propagator.";
AnalyzeTopSector::usage = "AnalyzeTopSector[topposi] gives the basic information of the topsector.";
Vacuum::usage = "Vacuum[m,n] returns the results of m-loop n-propagator single-mass vacuum integral.";


AllPossibleLoop::usage = "AllPossibleLoop[info0] gives all possible loops to insert eta.";
AllPossibleBranch::usage = "AllPossibleBranch[info0] gives all possible branches to insert eta.";
AllPossiblePropagator::usage = "AllPossiblePropagator[info0] gives all possible propagators to insert eta.";
AllPossibleMassivePropagator::usage = "AllPossibleMassivePropagator[info0] gives all possible massive propagators to insert eta.";
AllPossiblePrescription::usage = "AllPossiblePrescription[info0] gives all possible propagators gathered by prescription to insert eta.";
AllPossiblePosition::usage = "AllPossiblePosition[info0] gives all possible positions to insert eta.";
AllMode::usage = "AllMode[allposi] returns a possible choice in all mode.";
LoopMode::usage = "LoopMode[allposi] returns a possible choice in loop mode.";
BranchMode::usage = "BranchMode[allposi] returns a possible choice in branch mode.";
PropagatorMode::usage = "PropagatorMode[allposi] returns a possible choice in propagator mode.";
MassMode::usage = "MassMode[allposi] returns a possible choice in mass mode.";
PrescriptionMode::usage = "PrescriptionMode[allposi] returns a possible choice in prescription mode.";
AMFCandidateComponent::usage = "AMFCandidateComponent[info0, modefunc] returns a possible choice to insert eta.";
AMFCandidate::usage = "AMFCandidate[info, modefunc] returns a possible choice to insert eta.";
AutomaticMode::usage = "AutomaticMode represents the internal preference of the modes to insert eta.";
AMFPosition::usage = "AMFPosition[topposi, modefunc] returns a possible choice to insert eta.";


BranchToLoop::usage = "BranchToLoop[branch] generates a rule which can transforms loop momenta of branches into standard ones.";
BranchScale::usage = "BranchScale[branches, patt] returns whether momenta of branches are large or small.";
FindAllRegion::usage = "FindAllRegion[topposi] gives all possible retions near the infinity.";
RegionRule::usage = "RegionRule[patt] gives a transformation rule of loop momenta with given pattern.";
ExplicitRetionRule::usage = "ExplicitRetionRule[region] returns the readable replacement rules of loop momenta for current region.";
RegionPower::usage = "RegionPower[integrals, region] gives the leading power of integrals in the given region.";
BoundaryPattern::usage = "BoundaryPattern[regionpowers] generates the actual boundary leading powers when solving differential eqautions.";
FactorSum::usage = "FactorSum[sum] simplifies a summation.";
SimplifyIntegrand::usage = "SimplifyIntegrand[integrand] simplifies a integrand.";
BoundaryIntegrands::usage = "BoundaryIntegrands[integrals,border,region] gives boundary integrands corresponding to given integrals in given given with given boundary orders. ";
ApartRationals::usage = "ApartRationals[rationls] performs partial fraction to a list of rational functions.";
LaportaIntegrals::usage = "LaportaIntegrals[term] transforms a term into Larporta's notation.";
BoundaryIntegrals::usage = "BoundaryIntegrals[completede, integrands] generates boundary integrals.";
ReduceBoundary::usage = "ReduceBoundary[integrals,border,region,dir] reduces boundary integrals.";


$AMFDirectory::usage = "$AMFDirectory represents the working directory for auxiliary mass flow.";
AMFSystemDirectory::usage = "AMFSystemDirectory[sysid] returns the working directory for system with sysid.";
AMFSystemNextID::usage = "AMFSystemNextID[] returns id of next system in $AMFDirectory.";
AMFSystemPathTo::usage = "AMFSystemPathTo[sysid, keyword] returns the file path corresponding to the keyword for the system.";
AMFSystemPath::usage = "AMFSystemPath[keyword] returns the default relative file path corresponding to the keyword.";
AMFSystemWrite::usage = "AMFSystemWrite[sysid, keyword, exp] writes the expressions into the file specified by AMFSystemPathTo[sysid, keyword].";
AMFSystemRead::usage = "AMFSystemRead[sysid, keyword] reads the expressions in the file specified by AMFSystemPathTo[sysid, keyword].";


AMFSystemInitialize::usage = "AMFSystemInitialize[sysid, preferred, etac] writes the necessary information of the system into files.";
AMFSystemDifferentialEquation::usage = "AMFSystemDifferentialEquation[sysid] sets up the differential equation for the system.";
AMFSystemBoundaryOrder::usage = "AMFSystemBoundaryOrder[sysid] computes the boundary orders needed to solve the differential equations for the system.";
AMFSystemBoundaryCondition::usage = "AMFSystemBoundaryCondition[sysid] reduces the boundary integrals for the system.";
AMFSystemDirection::usage = "AMFSystemDirection[sysid] automatically defines the direction of analytic continuation for the system.";
AMFSystemSetup::usage = "AMFSystemSetup[sysid, preferred, etac] sets up a single system.";


AMFSystemEndingQ::usage = "AMFSystemEndingQ[preferred, endingscheme] judges whether the system should be an ending system according to the ending scheme, where endingscheme could be a list of defined schems.";
AMFSystemSetupMaster::usage = "AMFSystemSetupMaster[sysid, preferred, endingscheme] sets up a single syetem according to the ending scheme, where endingscheme could be a list of defined schems.";
AMFSystemsSetup::usage = "AMFSystemsSetup[preferred] sets up systems iteratively.";
AMFSystemsTree::usage = "AMFSystemsTree[headsysid] generates the tree structure of the systems.";
AMFSystemsEnding::usage = "AMFSystemsEnding[headsysid] gives the ending systems of a system tree.";


AMFSystemSolution::usage = "AMFSystemSolution[sysid, epslist] solves the input system and its subsystems and stores the results of locally preferred integrals.";
AMFSystemCombineSolution::usage = "AMFSystemCombineSolution[sysids] combines locally preferred integrals results to obtain globally preferred integrals.";
AMFSystemsSolution::usage = "AMFSystemsSolution[sysids, epslist] solves systems iteratively and return the resutls of globally preferred integrals.";


CacheDirectory::usage = "CacheDirectory[key] returns the cache directory determined by key.";
BlackBoxReduce::usage = "BlackBoxReduce[jints, jpreferred, dir] performs black-box reduction from jints to jpreferred.";
BlackBoxDiffeq::usage = "BlackBoxDiffeq[jpreferred, vars, dir] constructs differential equations with jpreferred as preferred masters.";
BlackBoxAMFlow::usage = "BlackBoxAMFlow[jints, epslist, dir] computes jints using black-box auxiliary mass flow.";


FitEps::usage = "FitEps[epslist, vlist, leading] fits a Laurant expansion with given interpolations.";
GenerateNumericalConfig::usage = "GenerateNumericalConfig[goal, order] generates a triplet {epslist, workingpre, xorder} for automatic evaluations.";
SolveIntegrals::usage = "SolveIntegrals[jints, goal, order] solves given integrals with given precision goal up to given eps order.";
ExpandGaugeX::usage = "ExpandGaugeX[dir] computes the asymptotic expansion of integrals near gaugex=0, where dir is the working directory.";
SolveIntegralsGaugeLink::usage = "SolveIntegralsGaugeLink[jints, goal, order] solves integrals with gauge link.";


Begin["`Private`"];


(* ::Subsection::Closed:: *)
(*common*)


(* ::Subsubsection::Closed:: *)
(*package*)


$PackageInfo = {"master", "DD/MM/YYYY"};
ep = Symbol["Global`eps"];
et = Symbol["Global`eta"];
$CTX = $Context;
$Current = DirectoryName[$InputFileName];
$DESolverPath = FileNameJoin[{$Current, "diffeq_solver", "DESolver.m"}];
$WolframPath = First[$CommandLine];
$AMFlowInfoKeyWords = {"Family", "Loop", "Leg", "Conservation", "Replacement", "Propagator", "Numeric", "NThread", "Prescription", "Cut"};
$MaxExtraPrecision = Infinity;


Family := AMFlowInfo["Family"];
Loop := AMFlowInfo["Loop"];
IndepLeg := Select[AMFlowInfo["Leg"], !MemberQ[Keys[AMFlowInfo["Conservation"]], #]&];
SPToSTU:= Module[{complete,keys,values,bare,full},
If[IndepLeg === {}, Return[{}]];
complete = Outer[Times, IndepLeg, IndepLeg]//Flatten//DeleteDuplicates;
keys = Expand[Keys[AMFlowInfo["Replacement"]]/.AMFlowInfo["Conservation"]];
values = Values[AMFlowInfo["Replacement"]];
bare = Coefficient[#, complete]&/@keys;
full = Append[Transpose[bare],values]//Transpose;
If[MatrixRank[bare]<Length[complete], Print["SPToSTU: insufficient replacement rules for all independent external scalar products."]; Abort[]];
If[MatrixRank[full]>Length[complete], Print["SPToSTU: inconsistent replacement rules."]; Abort[]];
Thread[complete -> RowReduce[full][[;;Length[complete], -1]]]
];
Propagator := AMFlowInfo["Propagator"]/.AMFlowInfo["Conservation"];
IBPRule := AMFlowInfo["Numeric"];
NThread := AMFlowInfo["NThread"];
Prescription := AMFlowInfo["Prescription"];
Cut := AMFlowInfo["Cut"];


DefinedKeyWords[]:=Select[$AMFlowInfoKeyWords, Head[AMFlowInfo[#]]=!=AMFlowInfo&];
ExtractGlobalVariables[]:=# -> AMFlowInfo[#]&/@DefinedKeyWords[];
DefineGlobalVariables[config_]:=Block[{}, UnsetGlobalVariables[]; (AMFlowInfo[#[[1]]] = #[[2]])&/@config];
UnsetGlobalVariables[keys_]:=Unset[AMFlowInfo[#]]&/@Intersection[keys, DefinedKeyWords[]];
UnsetGlobalVariables[]:=UnsetGlobalVariables[$AMFlowInfoKeyWords];
SaveGlobalVariables[n_]:=($Global[n] = ExtractGlobalVariables[]);
LoadGlobalVariables[n_]:=DefineGlobalVariables[$Global[n]];
PrintGlobalVariables[]:=Print/@ExtractGlobalVariables[];


InitializePackage[]:=Block[{},
Print[MinusString[50]];
Print[StringTemplate["AMFlow: package loaded
Author: Xiao Liu and Yan-Qing Ma
Current version: `ver`
Release date: `date`"][<|"ver" -> $PackageInfo[[1]], "date" -> $PackageInfo[[2]]|>]];
Print[MinusString[50]];
SetAMFOptions@@Options[SetAMFOptions];
SetReductionOptions@@Options[SetReductionOptions];
Print[MinusString[50]];
Print[
"To start evaluating a family of loop integrals, you need to define:
 - AMFlowInfo[\"Family\"] as the name of the family (should be a symbol)
 - AMFlowInfo[\"Loop\"] as a list of loop momenta like {l1, l2}
 - AMFlowInfo[\"Leg\"] as a list of external legs like {p1, p2, p3}
 - AMFlowInfo[\"Conservation\"] as a replacement rule of momentum conservation like {p3 -> -p1-p2}
 - AMFlowInfo[\"Replacement\"] as a list of complete replacement rules for scalar products among external legs like {p1^2 -> 0, p2^2 -> 0, p3^2 -> s} 
 - AMFlowInfo[\"Propagator\"] as a list of complete inverse propagators like {l1^2-msq, l2^2, (l1+l2+p1)^2, ...}
 - AMFlowInfo[\"Numeric\"] as a list of replacement rules for involved mass scales like {s -> 100, msq -> 1}
 - AMFlowInfo[\"NThread\"] as the number of threads in use
For phase-space integrations, you also need to define:
 - AMFlowInfo[\"Prescription\"] as a list with the same length as AMFlowInfo[\"Loop\"], each element being 1, -1 or 0 specifying the Feynman prescription of the corresponding loop, where 1 means +i0, -1 means -i0 and 0 means no prescription at all
 - AMFlowInfo[\"Cut\"] as a list with the same length as AMFlowInfo[\"Propagator\"], each element being 1 or 0 specifying whether the corresponding propagator is on cut or not"];
Print[MinusString[50]];
];


Options[SetAMFOptions] = {"AMFMode" -> "AutomaticMode", "EndingScheme" -> {"Tradition", "Cutkosky", "SingleMass"}, "D0" -> 4, "WorkingPre" -> 100, "ChopPre" -> 20, "XOrder" -> 100, "ExtraXOrder" -> 20, "LearnXOrder" -> -1, "TestXOrder" -> 5};
SetAMFOptions[opt___]:=Block[{},
If[MemberQ[Keys[{opt}], "AMFMode"], $AMFMode = "AMFMode"/.{opt}];
If[MemberQ[Keys[{opt}], "EndingScheme"], $EndingScheme = "EndingScheme"/.{opt}];
If[MemberQ[Keys[{opt}], "D0"], $D0 = "D0"/.{opt}];
If[MemberQ[Keys[{opt}], "WorkingPre"], $WorkingPre = "WorkingPre"/.{opt}];
If[MemberQ[Keys[{opt}], "ChopPre"], $ChopPre = "ChopPre"/.{opt}];
If[MemberQ[Keys[{opt}], "XOrder"], $XOrder = "XOrder"/.{opt}];
If[MemberQ[Keys[{opt}], "ExtraXOrder"], $ExtraXOrder = "ExtraXOrder"/.{opt}];
If[MemberQ[Keys[{opt}], "LearnXOrder"], $LearnXOrder = "LearnXOrder"/.{opt}];
If[MemberQ[Keys[{opt}], "TestXOrder"], $TestXOrder = "TestXOrder"/.{opt}];

PrintOptions[SetAMFOptions, $CTX];
];


Options[SetReductionOptions] = {"IBPReducer" -> "FiniteFlow+LiteRed", "BlackBoxRank" -> 3, "BlackBoxDot" -> 0, "ComplexMode" -> True, "DeleteBlackBoxDirectory" -> False};
SetReductionOptions[opt___]:=Block[{},
If[MemberQ[Keys[{opt}], "IBPReducer"], $IBPReducer = "IBPReducer"/.{opt}];
If[MemberQ[Keys[{opt}], "BlackBoxRank"], $BlackBoxRank = "BlackBoxRank"/.{opt}];
If[MemberQ[Keys[{opt}], "BlackBoxDot"], $BlackBoxDot = "BlackBoxDot"/.{opt}];
If[MemberQ[Keys[{opt}], "ComplexMode"], $ComplexMode = "ComplexMode"/.{opt}];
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

If[prop["ExitCode"]=!=0, Print["RunCommand: process failed" -> command]; Abort[]];
time
];


GetFile[file_]:=If[!FileExistsQ[file], Print["GetFile: file not found" -> file]; Abort[], Get[file]];
PutFile[exp_, file_]:=Block[{}, CreateDir[DirectoryName[file]]; Put[exp, file]];
CreateDir[dir_]:=If[!DirectoryQ[dir], CreateDirectory[dir]];
DeleteDir[dir_]:=If[DirectoryQ[dir], DeleteDirectory[dir, DeleteContents -> True]];


ToStringInput[exp_]:=ToString[exp, InputForm];
StringToTemplate[list_]:=StringTemplate[StringJoin[Riffle[list, "\n\n\n"]]];


SameSetQ[set1_,set2_]:=SubsetQ[set1, set2] && SubsetQ[set2, set1];


DynamicPartition[l_,p_]:=MapThread[l[[#;;#2]]&, {{0}~Join~Most@#+1, #}&@Accumulate@p];


MaximalGroup[matrix_]:= Flatten[FirstPosition[#, 1]&/@Select[RowReduce[Transpose@matrix], !AllTrue[#, #===0&]&]];


MinusString[n_]:=StringJoin@@ConstantArray["-", n];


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
exp = Exponent[prop, Loop];
loop = Pick[Loop, exp, 2];
If[loop==={}, Print["ToSquare: nonstandard denominator" -> prop]; Abort[]];
loop = loop[[1]];
coe = Coefficient[prop, loop, {2,1,0}];
{mom, mass} = Expand[Expand[{Sqrt[coe[[1]]]loop+coe[[2]]/(2*Sqrt[coe[[1]]]),coe[[3]]-Power[coe[[2]],2]/(4*coe[[1]])}]/.SPToSTU];
If[Intersection[Variables[mass], Loop]=!={}, Print["ToSquare: cannot make a squared denominator" -> prop]; Abort[]];
{mom, mass}
];
ToSquareAll[proplist_]:=Transpose[ToSquare/@proplist];


GenerateSquare[prop_, symbol_]:=Block[{coerule,linear,factor},
coerule = CoefficientRules[prop, Loop];
If[Max[Total/@Keys[coerule]]===2, Return[prop]];
If[Max[Total/@Keys[coerule]]===0, Print["GenerateSquare: this propagator seems to be a constant :)" -> prop]; Abort[]];
linear = FromCoefficientRules[Select[coerule, Total[Keys[#]]===1&], Loop];
factor = Select[FactorList[linear][[All,1]], Intersection[Variables[#], Loop]=!={} && Intersection[Variables[#], IndepLeg]==={}&];
If[Length[factor]=!=1, Print["GenerateSquare: cannot identify this denominator" -> prop]; Abort[]];
factor[[1]]^2+prop/symbol
];


SPList:=Join[DeleteDuplicates[Join@@Outer[Times, Loop, Loop]], Join@@Outer[Times, Loop, IndepLeg]];
SPListSymbol:=Symbol/@("SP"<>ToStringInput@#&/@Range[Length@SPList]);
DListSymbol:=Symbol/@("D"<>ToStringInput@#&/@Range[Length@SPList]);


GetPropagatorMatrix[prop_, splist_]:=Coefficient[#, splist]&/@prop;


CheckCompleteness[]:=Block[{rank},
rank = MatrixRank@GetPropagatorMatrix[Propagator, SPList];
If[rank < Length[SPList], Print["CheckCompleteness: propagators set is not complete. Try using ToCompleteExplicit to make it complete."]; Abort[]];
];


ToComplete[de_]:=Module[{pde,all,index},
If[Length[Loop]===0, Return[{}]];
pde = Power[Join[DeleteDuplicates[Join@@Outer[Plus,Loop,Loop]/.(2a_:>a)],Join@@Outer[Plus,Loop,IndepLeg]],2];
all = Expand@Join[de, pde]/.SPToSTU/.Thread[SPList->SPListSymbol];
index = MaximalGroup[GetPropagatorMatrix[all, SPListSymbol]];
all[[index]]
];


ToCompleteExplicit[de_]:=ToComplete[de]/.Thread[SPListSymbol -> SPList];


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


AnalyzeComponent[u_,f_,massterm_]:=Module[{var,loopnum,mass,fterms,vactest,vacQ},
var = Sort@Variables[u];
loopnum = CoefficientRules[u, var][[1,1]]//Total;
mass = Coefficient[massterm, var];
fterms = If[Head[#]===Plus, List@@#, {#}]&@Expand[f];
vactest = Table[If[Head@fterms[[i]]=!=Times, True, Length@Intersection[List@@fterms[[i]], var] < loopnum+1], {i, Length@fterms}];
vacQ = And@@vactest;
{vacQ, loopnum, var, mass}
];


AnalyzeTopology[{u_,f_,massterm_}, {cutpara_, presrule_}]:=Module[{components,info},
components = If[Head[#]===Times, List@@#, {#}]&@Factor[u];
info = {#, Sequence@@AnalyzeComponent[#, f, massterm]}&/@components;
info = Select[info, #[[3]]>0&];
info = Sort[info, #1[[3]]>=#2[[3]]&];
info = Append[#, Intersection[cutpara, #[[4]]]]&/@info;
info = Append[#, #[[4]]/.presrule]&/@info;
info
];


FactorizeFamily[denom_, patts_]:=Module[{u,f,massterm,info,index,u0,vacQ,var,mass,mono,tobeloop,mat,x,solved,redef},
{u, f, massterm} = EvaluateUF[denom];
info = AnalyzeTopology[{u, f, massterm}, {{}, {}}];
index = PositionIndex[FeynmanPara[Length[denom]]];

Table[
{u0, vacQ, var, mass} = info[[i, {1, 2, 4, 5}]];
mono = If[Head[u0]===Plus, List@@u0, {u0}];
If[vacQ===True && Count[mass, 1]===1 && Count[mass, 0]===Length[mass]-1, 
mono = SortBy[mono, !MemberQ[Variables[#], Pick[var, mass, 1][[1]]]&]];
tobeloop = Flatten[Variables[mono[[1]]]/.index];
mat = Coefficient[#, Loop]&/@ToSquareAll[denom[[tobeloop]]][[1]];
mat = RowReduce[Append[mat[[#]], -x[#]]&/@Range[Length[mat]]];
solved = FirstPosition[#, 1]&/@mat//Flatten;
redef = Table[Loop[[solved[[k]]]] -> Loop[[solved[[k]]]]-mat[[k]] . Append[Loop, 1], {k, Length[solved]}];
redef = Thread[Keys[redef] -> (Values[redef]/.Thread[x/@Range[Length[mat]] -> Keys[redef]])];
{Keys[redef], Expand[denom[[Flatten[var/.index]]]/.redef], patts[[All, Flatten[var/.index]]]}, {i, Length[info]}]
];


PrescriptionOfLoop[loop_]:=If[Head[Prescription]===List, Pick[Prescription, Loop, loop][[1]], 1];


PrescriptionOf[prop_]:=Module[{pres},
pres = PrescriptionOfLoop/@Intersection[Variables[prop], Loop];
If[AllTrue[pres, #===0&], Return[0]];
pres = Select[pres, #=!=0&];
If[AllTrue[pres, #===1&], Return[1]];
If[AllTrue[pres, #===-1&], Return[-1]];
$Failed
];


AnalyzeTopSector[topposi_]:=Module[{u,f,massterm,cutpara,pres,presrule},
{u, f, massterm} = EvaluateUF[Propagator[[topposi]]];
cutpara = If[Head[Cut]===List, Pick[FeynmanPara[Length@topposi], Cut[[topposi]], 1], {}];
pres = PrescriptionOf/@Propagator[[topposi]];
If[MemberQ[pres, $Failed], Print["AnalyzeTopSector: these propagators have conflict prescriptions" -> Pick[Propagator[[topposi]], pres, $Failed]]; Abort[]];
presrule = Thread[FeynmanPara[Length@topposi] -> pres];
AnalyzeTopology[{u, f, massterm}, {cutpara, presrule}]
];


Vacuum[1, 1] := -Gamma[-1 + ep];
Vacuum[2, 3] := -Gamma[1 - ep]^2*Gamma[ep]*Gamma[-1 + 2*ep]/Gamma[2 - ep];
Vacuum[3, 4] := Gamma[1 - ep]^3*Gamma[-1 + 2*ep]*Gamma[-2 + 3*ep]/Gamma[2 - ep];
Vacuum[3, 5] := -Gamma[2 - 3*ep]*Gamma[1 - ep]^4*Gamma[ep]^2*Gamma[-1 + 3*ep]/(Gamma[2 - 2*ep]^2*Gamma[2 - ep]);
Vacuum[4, 5] := -Gamma[1 - ep]^4*Gamma[-2 + 3*ep]*Gamma[-3 + 4*ep]/Gamma[2 - ep];
Vacuum[a___] := (Print["Vacuum: undefined single-mass vacuum integral" -> {a}]; Abort[];);


(* ::Subsubsection::Closed:: *)
(*scheme for eta*)


AllPossibleLoop[info0_]:=Module[{u,vacQ,loopnum,var,mass,cutvar,pres,findloop,subs,loops},
{u, vacQ, loopnum, var, mass, cutvar, pres} = info0;
(*x1 x2 + x2 x3 + x3 x1 \[Equal] x1 (x2 + x3) + x2 x3 means x2 and x3 are in the same loop*)
findloop[sub_]:=Sort[Select[If[Head[u]===Plus, List@@u, {u}]*sub^-1, PolynomialQ]];
subs = Times@@@Subsets[var, {loopnum-1}];
loops = DeleteDuplicates@Select[findloop/@subs, #=!={}&];
loops = Select[loops, Intersection[#, cutvar]==={}&];
Sort[loops, Length@#1<=Length@#2&]
];


AllPossibleBranch[info0_]:=Module[{u,vacQ,loopnum,var,mass,cutvar,pres,findbranch,branches},
{u, vacQ, loopnum, var, mass, cutvar, pres} = info0;
(*two propgators in the same branch cannot appear in a single monomial of u*)
findbranch[v_]:=Sort[Complement[var, Variables[Coefficient[u, v, 1]]]];
branches = DeleteDuplicates[findbranch/@var];
branches = Select[branches, Intersection[#, cutvar]==={}&];
Sort[branches, Length@#1<=Length@#2&]
];


AllPossiblePropagator[info0_]:=Module[{u,vacQ,loopnum,var,mass,cutvar,pres,branchlength,props},
{u, vacQ, loopnum, var, mass, cutvar, pres} = info0;
branchlength[v_]:=Length[Complement[var, Variables[Coefficient[u, v, 1]]]];
props = Transpose[{Complement[var, cutvar]}];
Sort[props, branchlength[#1[[1]]]>=branchlength[#2[[1]]]&]
];


AllPossibleMassivePropagator[info0_]:=Module[{u,vacQ,loopnum,var,mass,cutvar,pres,getmass,props,massiveprops,indepQ},
{u, vacQ, loopnum, var, mass, cutvar, pres} = info0;
Table[getmass[var[[i]]] = mass[[i]], {i, Length@var}];
props = Flatten@AllPossiblePropagator[info0];
massiveprops = Select[props, getmass[#]=!=0&];
massiveprops = GatherBy[massiveprops, getmass];
indepQ[mprops_]:=!MemberQ[Variables[Values[SPToSTU]], getmass[mprops[[1]]]];
Sort[massiveprops, Boole[indepQ[#1]]>=Boole[indepQ[#2]]&]
];


AllPossiblePrescription[info0_]:=Module[{u,vacQ,loopnum,var,mass,cutvar,pres,props},
{u, vacQ, loopnum, var, mass, cutvar, pres} = info0;
props = Pick[var, pres, -1];
Transpose[{Complement[props, cutvar]}]
];


AllPossiblePosition[info0_]:={AllPossibleLoop[info0], AllPossibleBranch[info0], AllPossiblePropagator[info0], AllPossibleMassivePropagator[info0], AllPossiblePrescription[info0]};


AllMode[{loops_,branches_,props_,massiveprops_,presprops_}]:=If[props=!={}, Join@@props, Nothing[]];
LoopMode[{loops_,branches_,props_,massiveprops_,presprops_}]:=If[loops=!={}, loops[[1]], Nothing[]];
BranchMode[{loops_,branches_,props_,massiveprops_,presprops_}]:=If[branches=!={}, branches[[1]], Nothing[]];
PropagatorMode[{loops_,branches_,props_,massiveprops_,presprops_}]:=If[props=!={}, props[[1]], Nothing[]];
MassMode[{loops_,branches_,props_,massiveprops_,presprops_}]:=If[massiveprops=!={}, massiveprops[[1]], Nothing[]];
PrescriptionMode[{loops_,branches_,props_,massiveprops_,presprops_}]:=If[presprops=!={}, Join@@presprops, Nothing[]];


AMFCandidateComponent[info0_, modefunc_]:=Module[{u,vacQ,loopnum,var,mass,cutvar,pres,posi},
{u, vacQ, loopnum, var, mass, cutvar, pres} = info0;
posi = AllPossiblePosition[info0];
Which[!(cutvar==={} && vacQ===True), modefunc[posi],
!(Count[mass, 1]===1 && Count[mass, 0]===Length@mass-1), BranchMode[posi],
True, Nothing[]]
];


AMFCandidate[info_, modefunc_]:=Module[{candidates},
candidates = AMFCandidateComponent[#, modefunc]&/@info;
If[modefunc===PrescriptionMode || candidates==={}, candidates = Join@@candidates, candidates = candidates[[1]]];
candidates
];
AMFCandidate[info_, AutomaticMode]:=Module[{candidates},
candidates = AMFCandidate[info, #]&/@{PrescriptionMode, MassMode, PropagatorMode};
candidates = Select[candidates, #=!={}&];
If[candidates==={}, {}, candidates[[1]]]
];


AMFPosition[topposi_, modefunc_]:=Module[{etac,pres,info,candidates,etaposi},
etac = ConstantArray[0, Length[Propagator]];
If[topposi==={}, Return[etac]];
info = AnalyzeTopSector[topposi];
candidates = AMFCandidate[info, modefunc];
If[candidates==={} && modefunc=!=AutomaticMode, candidates = AMFCandidate[info, AutomaticMode]];
etac[[topposi]] = etac[[topposi]] - Coefficient[Total[candidates], FeynmanPara[Length@topposi]];
etac
];


(* ::Subsubsection::Closed:: *)
(*boundary*)


BranchToLoop[candidate_]:=If[Det@#===0, $Failed, Thread[Loop->Inverse[#] . Loop]]&@Normal[CoefficientArrays[candidate, Loop]][[2]];


BranchScale[branch_, scale_]:=Table[If[And@@(FreeQ[branch[[i]], #]&/@Pick[Loop, scale, 1]), 0, 1], {i, Length@branch}];


FindAllRegion[topposi_]:=Module[{branch0,branch,cutbranch,cutposi,trans,patt,regions,pres},
branch0 = ToSquareAll[Propagator][[1]]/.Thread[IndepLeg -> 0];
branch = DeleteDuplicates[branch0[[topposi]]];
cutbranch = If[Head[Cut]===List, Pick[branch0, Cut, 1], {}];
cutposi = Flatten@Table[Position[Expand[branch-cutbranch[[i]]], 0], {i, Length@cutbranch}];
trans = Select[BranchToLoop/@Tuples[branch, Length@Loop], #=!=$Failed&];
patt = Tuples[{0, 1}, Length@Loop];
regions = Join@@Table[{trans[[i]], patt[[j]], BranchScale[branch/.trans[[i]], patt[[j]]]}, {i, Length@trans}, {j, Length@patt}];
regions = Select[regions, AllTrue[#[[-1, cutposi]], #===0&]&];
regions = GatherBy[regions, Last][[All, All, ;;2]];
pres = PrescriptionOf/@branch;
regions = Select[#, PrescriptionOf/@Expand[branch/.#[[1]]]===pres&]&/@regions;
If[AnyTrue[regions, #==={}&], Print["FindAllRegion: some regions are prohibited by prescriptions."]; Abort[]];
regions[[All,1]]
];


RegionRule[patt_]:=Thread[Loop->Power[et, patt/2]Loop];


ExplicitRetionRule[region_]:=Thread[Keys[region[[1]]] -> (Values[region[[1]]]/.RegionRule[region[[2]]])];


RegionPower[integrals_, region_]:=Module[{trans,scale,fullde,factor,powers,p,behavior,beh},
{trans, scale} = region;
fullde = Expand[Propagator/.trans/.RegionRule[scale]];
factor = If[FreeQ[#, et], 1, et]&/@fullde;
powers = p/@Range[Length@Propagator];
behavior = Expand[(2-ep)Total[scale]-Total@Pick[powers, factor, et]];
beh[mi_]:=behavior/.Thread[powers -> FromJ[mi]];
beh/@integrals
];


BoundaryPattern[powers_]:=Block[{group,standard,powers2},
group = Gather[powers[[All,1]], IntegerQ[Expand[#1-#2]]&];
Table[standard[group[[i,j]]] = group[[i,1]], {i, Length[group]}, {j, Length[group[[i]]]}];
powers2 = standard[#[[1]]] -> Expand[# - standard[#[[1]]]]&/@powers;
#[[1,1]] + Max/@Transpose[#[[All,2]]]&/@GatherBy[powers2, Keys]
];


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
fullde = Expand[fullde*factor^-1]/.SPToSTU/.Thread[SPList->SPListSymbol];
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
If[Length@ruled=!=1, Print["LaportaIntegrals: denominator is not a monomial of DListSymbol" -> term]; Abort[]];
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

Table[{#[[1]]^2+#[[2]]&@ToSquareAll[familyde@families[[i]]], DynamicPartition[integrals[#, families[[i]]]&/@Range[Length@integrands2], partition]}, {i, Length@families}]
];


ReduceBoundary[integrals_, border_, region_, dir_]:=Module[{powers,boundary,prop,allintegrals,thisid,cutde,cut,config,masters,rules,f,table,str,coe},
powers = RegionPower[integrals, region];
boundary = BoundaryIntegrals@@BoundaryIntegrands[integrals, border, region];
Table[
prop = boundary[[i, 1]];
allintegrals = DeleteDuplicates[Keys/@Flatten[boundary[[i,2]],2]];

SaveGlobalVariables[thisid];
If[Head[Cut]===List,
cutde = Pick[Propagator/.region[[1]], Cut, 1];
cut = If[MemberQ[Expand[#-cutde]/.SPToSTU, 0], 1, 0]&/@prop;
If[Count[cut, 1]=!=Count[Cut, 1], Print["ReduceBoundary: eta may have been inserted to cut denominators."]; Abort[]];
AMFlowInfo["Cut"] = cut];
AMFlowInfo["Propagator"] = prop;
config = ExtractGlobalVariables[];
{masters, rules} = BlackBoxReduce[ToJ/@allintegrals, {}, dir];
LoadGlobalVariables[thisid];

If[masters==={}, Nothing[],
ClearAll[f];
f[___]:=ConstantArray[0, Length@masters];
Table[f[FromJ@rules[[k, 1]]] = rules[[k, 2]], {k, Length@rules}];
table = Table[
str = boundary[[i, 2, j, k]];
coe = Together[Total[f[#[[1]]]*#[[2]]&/@str]/.IBPRule];
If[coe===0, coe = ConstantArray[0, Length@masters]];
coe, {j, Length@boundary[[i,2]]}, {k,Length@boundary[[i,2,j]]}];
{powers, config, masters, table}], {i, Length@boundary}]
];


(* ::Subsection::Closed:: *)
(*auxiliary mass flow*)


(* ::Subsubsection::Closed:: *)
(*file structures*)


AMFSystemDirectory[sysid_]:=FileNameJoin[{$AMFDirectory, ToStringInput[sysid]}];
AMFSystemNextID[]:=Block[{i = 1}, While[DirectoryQ[AMFSystemDirectory[i]], i++]; i];
AMFSystemPathTo[sysid_, keyword_]:=FileNameJoin[{AMFSystemDirectory[sysid], AMFSystemPath[keyword]}];


AMFSystemPath["Config"] = "config";
AMFSystemPath["Preferred"] = "preferred";
AMFSystemPath["GlobalPreferred"] = "globalpreferred";
AMFSystemPath["SubSystem"] = "subsystem";
AMFSystemPath["DiffeqSetup"] = "diffeqsetup";
AMFSystemPath["Masters"] = "masters";
AMFSystemPath["Diffeq"] = "diffeq";
AMFSystemPath["BPattern"] = "bpattern";
AMFSystemPath["BOrder"] = "border";
AMFSystemPath["BoundaryReduce"] = "boundaryreduce";
AMFSystemPath["Boundary"] = "boundary";
AMFSystemPath["Direction"] = "direction";
AMFSystemPath["BoundaryMI"] = "boundarymi";
AMFSystemPath["Solution"] = "solution";
AMFSystemPath["EpsList"] = "epslist";
AMFSystemPath[a___]:=(Print["AMFSystemPath: undefined keyword" -> {a}]; Abort[];);


AMFSystemWrite[sysid_, keyword_, exp_]:=PutFile[exp, AMFSystemPathTo[sysid, keyword]];
AMFSystemRead[sysid_, keyword_]:=GetFile[AMFSystemPathTo[sysid, keyword]];


(* ::Subsubsection::Closed:: *)
(*setup a system*)


AMFSystemInitialize[sysid_, preferred_, etac_]:=Module[{thisid},
SaveGlobalVariables[thisid];
AMFlowInfo["Propagator"] = Propagator + et*etac;
PrintGlobalVariables[];
AMFSystemWrite[sysid, "Config", ExtractGlobalVariables[]];
AMFSystemWrite[sysid, "Preferred", preferred];
LoadGlobalVariables[thisid];
];


AMFSystemDifferentialEquation[sysid_]:=Module[{time1,thisid,res,time2},
Print[StringTemplate["AMFSystemDifferentialEquation: preparing differential equations for system `1`."][ToStringInput[sysid]]];
time1 = AbsoluteTime[];
SaveGlobalVariables[thisid];
DefineGlobalVariables[AMFSystemRead[sysid, "Config"]];
res = BlackBoxDiffeq[AMFSystemRead[sysid, "Preferred"], {et}, AMFSystemPathTo[sysid, "DiffeqSetup"]];
AMFSystemWrite[sysid, "Masters", res[[1]]];
AMFSystemWrite[sysid, "Diffeq", res[[3, 1]]];
LoadGlobalVariables[thisid];
time2 = AbsoluteTime[];
Print[StringTemplate["AMFSystemDifferentialEquation: differential equations for system `1` prepared in `2`s."][ToStringInput[sysid], ToStringInput[Ceiling[time2-time1]]]];
];


AMFSystemBoundaryOrder[sysid_]:=Module[{time1,template,rule,thisid,demi,regions,powers,pattern,name,time2},
Print[StringTemplate["AMFSystemBoundaryOrder: determining boundary orders for system `1`."][ToStringInput[sysid]]];
time1 = AbsoluteTime[];
template = StringToTemplate[{
"If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName//SetDirectory;
Get[`desolver`];
SetDefaultOptions[];
SetExpansionOptions[\"ExtraXOrder\" -> `exorder`];",
"If[!FileExistsQ[`diffeq`], Print[\"error: diffeq not found.\"]; Abort[]];
diffeq = Get[`diffeq`];
{regions, powers, pattern} = Get[`bpattern`];",
"epsrule = {eps \[Rule] 10^-4};
deinf = Together[-Power[eta,-2](diffeq/.epsrule/.eta -> 1/eta)];
npattern = -pattern/.epsrule;
orders = DetermineBoundaryOrder[deinf, #]&/@npattern;",
"border = Table[
k = Select[Range[Length[pattern]], IntegerQ[pattern[[#, 1]]-powers[[i, 1]]]&][[1]];
orders[[k]]-(pattern[[k]]-powers[[i]]),  {i, Length[powers]}];
border = Map[If[#<0,-1,#]&, border, {2}];",
"Put[border, `border`];
Quit[];"}];

rule = <|
"desolver" -> ToStringInput[$DESolverPath], 
"exorder" -> ToStringInput[$ExtraXOrder],
"diffeq" -> ToStringInput[AMFSystemPath["Diffeq"]],
"bpattern" -> ToStringInput[AMFSystemPath["BPattern"]],
"border" -> ToStringInput[AMFSystemPath["BOrder"]]
|>;

SaveGlobalVariables[thisid];
DefineGlobalVariables[AMFSystemRead[sysid, "Config"]];
demi = AMFSystemRead[sysid, "Masters"];
regions = FindAllRegion[GetTopPosition[demi]];
powers = RegionPower[demi, #]&/@regions;
pattern = BoundaryPattern[powers];
AMFSystemWrite[sysid, "BPattern", {regions, powers, pattern}];
LoadGlobalVariables[thisid];

name = AMFSystemPathTo[sysid, "BOrder"];
FileTemplateApply[template, rule, name<>".wl"];
RunCommand[{$WolframPath, "-noprompt", "-script", name<>".wl"}, "log" -> name<>".log"];
time2 = AbsoluteTime[];
Print[StringTemplate["AMFSystemBoundaryOrder: boundary orders for system `1` determined in `2`s."][ToStringInput[sysid], ToStringInput[Ceiling[time2-time1]]]];
];


AMFSystemBoundaryCondition[sysid_]:=Module[{time1,demi,border,regions,powers,pattern,thisid,boundaries,reduce,time2},
Print[StringTemplate["AMFSystemBoundaryCondition: preparing boundary integrals for system `1`."][ToStringInput[sysid]]];
time1 = AbsoluteTime[];
demi = AMFSystemRead[sysid, "Masters"];
border = AMFSystemRead[sysid, "BOrder"];
{regions, powers, pattern} = AMFSystemRead[sysid, "BPattern"];
Print[StringTemplate["AMFSystemBoundaryCondition: `1` possible integration regions near the Infinity."][ToStringInput[Length[regions]]]];

SaveGlobalVariables[thisid];
DefineGlobalVariables[AMFSystemRead[sysid, "Config"]];
boundaries = Join@@Table[
Print[StringTemplate["AMFSystemBoundaryCondition: region `1` with transformation `2`."][ToStringInput[i], ToStringInput[ExplicitRetionRule[regions[[i]]]]]];
reduce = ReduceBoundary[demi, border[[i]], regions[[i]], AMFSystemPathTo[sysid, "BoundaryReduce"]];
Print[StringTemplate["AMFSystemBoundaryCondition: region `1` finished."][ToStringInput[i]]];
reduce, {i, Length[regions]}];
AMFSystemWrite[sysid, "Boundary", boundaries];
LoadGlobalVariables[thisid];
time2 = AbsoluteTime[];
Print[StringTemplate["AMFSystemBoundaryCondition: boundary integrals for system `1` prepared in `2`s."][ToStringInput[sysid], ToStringInput[Ceiling[time2-time1]]]];
];


AMFSystemDirection[sysid_]:=Module[{thisid,prop,pres,direction},
SaveGlobalVariables[thisid];
DefineGlobalVariables[AMFSystemRead[sysid, "Config"]];
prop = Select[Propagator, !FreeQ[#, et]&];
pres = PrescriptionOf[Total[Variables[prop]]];
If[pres===$Failed, Print["AMFSystemDirection: cannot define a self-consistent direction for continuation."]; Abort[]];
direction = If[pres===-1, "Im", "NegIm"];
AMFSystemWrite[sysid, "Direction", direction];
LoadGlobalVariables[thisid];
Print[StringTemplate["AMFSystemDirection: direction of continuation for system `1` is `2`."][ToStringInput[sysid], ToStringInput[direction]]];
];


AMFSystemSetup[sysid_, preferred_, etac_]:=Module[{time1,thisid,time2},
Print[StringTemplate["AMFSystemSetup: setting up system `1`."][ToStringInput[sysid]]];
time1 = AbsoluteTime[];
Print[MinusString[15]];
AMFSystemInitialize[sysid, preferred, etac];
Print[MinusString[15]];

If[AllTrue[etac, #===0&], Print["AMFSystemSetup: this is an ending system."],
AMFSystemDifferentialEquation[sysid];
Print[MinusString[15]];
AMFSystemBoundaryOrder[sysid];
Print[MinusString[15]];
AMFSystemBoundaryCondition[sysid];
Print[MinusString[15]];
AMFSystemDirection[sysid]];

Print[MinusString[15]];
time2 = AbsoluteTime[];
Print[StringTemplate["AMFSystemSetup: system `1` set up in `2`s."][ToStringInput[sysid], ToStringInput[Ceiling[time2-time1]]]];
];


(* ::Subsubsection::Closed:: *)
(*iterative setup*)


AMFSystemEndingQ[preferred_, schemes_List]:=AllTrue[AMFSystemEndingQ[preferred, #]&/@schemes, TrueQ];
AMFSystemEndingQ[preferred_, "Trivial"]:=False;
AMFSystemEndingQ[preferred_, "Tradition"]:=AllTrue[AMFPosition[GetTopPosition[preferred], ToExpression[$AMFMode]], #===0&];
AMFSystemEndingQ[preferred_, "Cutkosky"]:=Module[{posi,info,cutcom},
If[!AMFSystemEndingQ[preferred, "Tradition"], Return[True]];
posi = GetTopPosition[preferred];
info = AnalyzeTopSector[posi];
cutcom = Select[info, SameSetQ[#[[4]], #[[6]]]&];
Length[cutcom]=!=1
];
AMFSystemEndingQ[preferred_, "SingleMass"]:=Module[{posi,info,cutcom},
If[!AMFSystemEndingQ[preferred, "Tradition"], Return[True]];
posi = GetTopPosition[preferred];
info = AnalyzeTopSector[posi];
cutcom = Select[info, SameSetQ[#[[4]], #[[6]]]&];
If[Length[cutcom]=!=0, Return[True]];
AnyTrue[Join@@(FromJ/@preferred), #<0&]
];


AMFSystemSetupMaster[sysid_, preferred_, schemes_List]:=Module[{endingQ,scheme},
endingQ = AMFSystemEndingQ[preferred, #]&/@schemes;
scheme = Pick[schemes, endingQ, False][[1]];
AMFSystemSetupMaster[sysid, preferred, scheme]
];
AMFSystemSetupMaster[sysid_, preferred_, "Trivial"]:=Module[{},
AMFSystemSetup[sysid, preferred, Table[0, Length[Propagator]]];
AMFSystemWrite[sysid, "GlobalPreferred", {preferred, Table[1, Length[preferred]], preferred, Identity}];
{sysid}
];
AMFSystemSetupMaster[sysid_, preferred_, "Tradition"]:=Module[{posi,etac},
posi = GetTopPosition[preferred];
etac = AMFPosition[posi, ToExpression[$AMFMode]];
AMFSystemSetup[sysid, preferred, etac];
AMFSystemWrite[sysid, "GlobalPreferred", {preferred, Table[1, Length[preferred]], preferred, Identity}];
{sysid}
];
AMFSystemSetupMaster[sysid_, preferred_, "Cutkosky"]:=Module[{posi,info,cutcom,thisid,prefactor,etac},
posi = GetTopPosition[preferred];
info = AnalyzeTopSector[posi];
cutcom = Select[info, SameSetQ[#[[4]], #[[6]]]&];
SaveGlobalVariables[thisid];
UnsetGlobalVariables[{"Prescription", "Cut"}];
prefactor = ConstantArray[2 (Pi^(2-ep)*(2Pi)^(2ep-4))^cutcom[[1,3]] (-1)^(cutcom[[1,3]]+1), Length[preferred]];
etac = AMFPosition[posi, ToExpression[$AMFMode]];
AMFSystemSetup[sysid, preferred, etac];
AMFSystemWrite[sysid, "GlobalPreferred", {preferred, prefactor, preferred, Im}];
LoadGlobalVariables[thisid];
{sysid}
];
AMFSystemSetupMaster[sysid_, preferred_, "SingleMass"]:=Module[{posi,faminfo,thisid,loop,prop,mas,drop,droploop,jpre,prefactor,m,n,etac},
posi = GetTopPosition[preferred];
faminfo = FactorizeFamily[Propagator[[posi]]/.Thread[IndepLeg -> 0], FromJ[#][[posi]]&/@preferred];
Table[
SaveGlobalVariables[thisid];
{loop, prop, mas} = faminfo[[i]];
drop = Position[ToSquareAll[prop][[2]], -1][[1, 1]];
droploop = ToSquare[prop[[drop]]][[1]];
AMFlowInfo["Loop"] = Select[loop, #=!=droploop&];
AMFlowInfo["Leg"] = {droploop};
AMFlowInfo["Conservation"] = {};
AMFlowInfo["Replacement"] = {droploop^2 -> -1};
AMFlowInfo["Propagator"] = ToCompleteExplicit[Drop[prop, {drop}]];
AMFlowInfo["Numeric"] = {};
UnsetGlobalVariables[{"Prescription", "Cut"}];
jpre = ToJ[PadRight[Drop[#, {drop}], Length[Propagator]]]&/@mas;
prefactor = Simplify[((-1)^(-n)*Gamma[2-ep-m]*Gamma[-2+ep+m+n])/(Gamma[2-ep]*Gamma[n])/.{n -> mas[[All, drop]], m -> Total/@mas-mas[[All, drop]]-(Length[loop]-1)*(2-ep)}];
etac = AMFPosition[GetTopPosition[jpre], ToExpression[$AMFMode]];
AMFSystemSetup[sysid+i-1, DeleteDuplicates[jpre], etac];
AMFSystemWrite[sysid+i-1, "GlobalPreferred", {preferred, prefactor, jpre, Identity}];
LoadGlobalVariables[thisid];
sysid+i-1, {i, Length[faminfo]}]
];


AMFSystemsSetup[preferred_]:=Module[{sysids,thisid,boundary,subsystem},
If[!MemberQ[{"AutomaticMode", "PrescriptionMode", "MassMode", "PropagatorMode", "BranchMode", "LoopMode", "AllMode"}, $AMFMode], 
Print["AMFSystemsSetup: undefined AMFMode, use default mode instead."];
$AMFMode = "AMFMode"/.Options[SetAMFOptions]];
If[preferred==={}, Print["AMFSystemsSetup: no preferred masters input."]; Abort[]];
Print[MinusString[30]];
sysids = AMFSystemSetupMaster[AMFSystemNextID[], preferred, Append[$EndingScheme, "Trivial"]];

SaveGlobalVariables[thisid];
Table[subsystem = {};
If[FileExistsQ[AMFSystemPathTo[sysid, "Masters"]],
boundary = AMFSystemRead[sysid, "Boundary"];
Table[
DefineGlobalVariables[boundary[[i, 2]]];
AppendTo[subsystem, AMFSystemsSetup[boundary[[i, 3]]]], {i, Length@boundary}]];
AMFSystemWrite[sysid, "SubSystem", subsystem], {sysid, sysids}];
LoadGlobalVariables[thisid];

sysids
];


AMFSystemsTree[headsysid_]:=Module[{rule},
rule = {headsysid -> AMFSystemRead[headsysid, "SubSystem"]};
Join[rule, Sequence@@AMFSystemsTree/@Flatten[Values[rule]]]
];


AMFSystemsEnding[headsysid_]:=Keys@Select[AMFSystemsTree[headsysid], #[[2]]==={}&];


(* ::Subsubsection::Closed:: *)
(*solve*)


AMFSystemSolution[sysid_, epslist_]:=Module[{time1,preferred,subsystem,boundarymi,template,rule,name,time2},
Print[StringTemplate["AMFSystemSolution: solving system `1`."][ToStringInput[sysid]]];
time1 = AbsoluteTime[];

preferred = AMFSystemRead[sysid, "Preferred"];
subsystem = AMFSystemRead[sysid, "SubSystem"];
AMFSystemWrite[sysid, "EpsList", epslist];

If[subsystem==={} && GetTopPosition[preferred]==={}, 
Print[StringTemplate["AMFSystemSolution: boundary integrals of system `1` are trivial."][ToStringInput[sysid]]];
AMFSystemWrite[sysid, "Solution", Thread[preferred -> ConstantArray[1, {Length[preferred], Length[epslist]}]]]];

If[subsystem==={} && GetTopPosition[preferred]=!={},
Print[StringTemplate["AMFSystemSolution: boundary integrals of system `1` should be input by hand using AMFSystemWrite[`1`, \"Solution\", sol]."][ToStringInput[sysid]]]];

If[subsystem=!={},
Print[StringTemplate["AMFSystemSolution: boundary integrals of system `1` will be obtained from solutions of subsystems."][ToStringInput[sysid]]];
Print[StringTemplate["AMFSystemSolution: subsystems of system `1` are `2`."][ToStringInput[sysid], ToStringInput[subsystem]]];
boundarymi = {};
Table[Print[StringTemplate["AMFSystemSolution: now dealing with subsystems `1` of system `2`."][ToStringInput[subsystem[[i]]], ToStringInput[sysid]]];
AppendTo[boundarymi, AMFSystemsSolution[subsystem[[i]], epslist]];
Print[StringTemplate["AMFSystemSolution: subsystems `1` of system `2` done."][ToStringInput[subsystem[[i]]], ToStringInput[sysid]]], {i, Length@subsystem}];
AMFSystemWrite[sysid, "BoundaryMI", boundarymi];

template = StringToTemplate[{
"If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName//SetDirectory;
Get[`desolver`];",
"masters = Get[`masters`];
diffeq = Get[`diffeq`];
boundary = Get[`boundary`];
direction = Get[`direction`];
epslist = Get[`epslist`];
boundaryMI = Get[`boundarymi`];
{regions, powers, pattern} = Get[`bpattern`];",
"pattern = Select[pattern, AnyTrue[Flatten[#[[1]]-boundary[[All,1]]], IntegerQ]&];",
"sol[n_]:=Module[{epsrule, evaluate, tobcs, bmi, de, bc},
SetDefaultOptions[];
SetGlobalOptions[\"WorkingPre\" -> `wkpre`, \"ChopPre\" -> `cppre`];
SetExpansionOptions[\"XOrder\" -> `xorder`, \"ExtraXOrder\" -> `exorder`, \"LearnXOrder\" -> `lorder`, \"TestXOrder\" -> `torder`];
SetRunningOptions[\"RunDirection\" -> direction];
evaluate[tab_,list_]:=Map[#.list&,tab/.epsrule,{2}];
tobcs[beh_,tab_]:=MapThread[Thread[#1-Range[0,Length@#2-1]->#2]& ,{beh/.epsrule,tab}];
epsrule = {eps -> epslist[[n]]};
bmi = Map[N[#, $MinPrecision]&, Values[boundaryMI][[All,All,n]], {2}];
de = Together[diffeq/.epsrule];
bc = MapThread[tobcs[#1, evaluate[#2, #3]]&, {boundary[[All,1]], boundary[[All,-1]], bmi}];
bc = Join@@@Transpose[bc];
bc = MapThread[Join[#1,#2]&, {bc, Transpose[Thread/@Thread[(pattern/.epsrule) -> 0]]}];
AMFlow[de, bc]];",
"LaunchKernels[`kernel`];
results = ParallelTable[sol[i], {i, Length[epslist]}, DistributedContexts -> All];
CloseKernels[];",
"Put[Thread[masters -> Transpose[results]], `solution`];",
"Quit[];"}];

rule = <|
"desolver" -> ToStringInput[$DESolverPath],
"masters" -> ToStringInput[AMFSystemPath["Masters"]],
"diffeq" -> ToStringInput[AMFSystemPath["Diffeq"]],
"boundary" -> ToStringInput[AMFSystemPath["Boundary"]],
"direction" -> ToStringInput[AMFSystemPath["Direction"]],
"epslist" -> ToStringInput[AMFSystemPath["EpsList"]],
"boundarymi" -> ToStringInput[AMFSystemPath["BoundaryMI"]],
"bpattern" -> ToStringInput[AMFSystemPath["BPattern"]],
"wkpre" -> ToStringInput[$WorkingPre],
"cppre" -> ToStringInput[$ChopPre],
"xorder" -> ToStringInput[$XOrder],
"exorder" -> ToStringInput[$ExtraXOrder],
"lorder" -> ToStringInput[$LearnXOrder],
"torder" -> ToStringInput[$TestXOrder],
"kernel" -> ToStringInput[NThread],
"solution" -> ToStringInput[AMFSystemPath["Solution"]]
|>;

name = AMFSystemPathTo[sysid, "Solution"];
FileTemplateApply[template, rule, name<>".wl"];
Print[StringTemplate["AMFSystemSolution: all subsystems of system `1` done, solving differential equations."][ToStringInput[sysid]]];
RunCommand[{$WolframPath, "-noprompt", "-script", name<>".wl"}, "log"->name<>".log"];
Print[StringTemplate["AMFSystemSolution: differential equations of system `1` solved."][ToStringInput[sysid]]]];

time2 = AbsoluteTime[];
Print[StringTemplate["AMFSystemSolution: system `1` solved in `2`s."][ToStringInput[sysid], ToStringInput[Ceiling[time2-time1]]]];
];


AMFSystemCombineSolution[sysids_]:=Module[{all,global,coe,local,op,sol,epslist},
all = Table[
{global, coe, local, op} = AMFSystemRead[sysid, "GlobalPreferred"];
sol = AMFSystemRead[sysid, "Solution"];
epslist = AMFSystemRead[sysid, "EpsList"];
If[!SubsetQ[Keys[sol], local], Print["AMFSystemCombineSolution: some boundary integrals have not been solved yet in this system" -> sysid]; Abort[]];
Thread[global -> Transpose[coe/.ep -> #&/@epslist]*op[local/.sol]], {sysid, sysids}];
If[SameQ@@Keys[all]=!=True, Print["AMFSystemCombineSolution: unmatched systems" -> sysids]; Abort[]];
Thread[Keys[all][[1]] -> Times@@Values[all]]
];


AMFSystemsSolution[sysids_, epslist_]:=Block[{},
Table[Print[MinusString[30]];
AMFSystemSolution[sysid, epslist], {sysid, sysids}];
AMFSystemCombineSolution[sysids]
];


(* ::Subsection::Closed:: *)
(*black-box functions*)


(* ::Subsubsection::Closed:: *)
(*basic usage*)


CacheDirectory[key_]:=FileNameJoin[{If[$FrontEnd===Null, $InputFileName, NotebookFileName[]]//DirectoryName, "cache", ToStringInput[Family]<>"_"<>key}];


BlackBoxReduce[jints_, jpreferred_, dir_:Unevaluated[CacheDirectory["reduce"]]]:=Block[{dir0,top,rank,dot,res},
If[jints === {}, Return[{{}, {}}]];
dir0 = Evaluate[dir];
top = GetTopSector[Join[jints, jpreferred]];
rank = Max[$BlackBoxRank, JRank/@Join[jints, jpreferred]];
dot = Max[$BlackBoxDot, JDot/@Join[jints, jpreferred]];
IBPSystem[top, rank, dot, jpreferred, $ComplexMode, dir0];
res = AnalyticReduction[jints];
If[$DeleteBlackBoxDirectory===True, DeleteDir[dir0]];
res
];


BlackBoxDiffeq[jpreferred_, vars_, dir_:Unevaluated[CacheDirectory["diffeq"]]]:=Block[{dir0,top,rank,dot,res},
If[jpreferred === {}, Print["BlackBoxDiffeq: no preferred masters input."]; Abort[]];
dir0 = Evaluate[dir];
top = GetTopSector[jpreferred];
rank = Max[$BlackBoxRank, JRank/@jpreferred];
dot = Max[$BlackBoxDot, JDot/@jpreferred+1];
IBPSystem[top, rank, dot, jpreferred, $ComplexMode, dir0];
res = DifferentialEquation[vars];
If[$DeleteBlackBoxDirectory===True, DeleteDir[dir0]];
res
];


BlackBoxAMFlow[jints_, epslist_, dir_:Unevaluated[CacheDirectory["amflow"]]]:=Block[{times,dir0,$AMFDirectory,$EndingScheme,time1,masters,rules,time2,sol,sysids,zeroints,timef},
Print["BlackBoxAMFlow: please note that the option value of \"EndingScheme\" will not affect this function at all."];
Print["BlackBoxAMFlow: started."];
times = AbsoluteTime[];
dir0 = Evaluate[dir];
$AMFDirectory = dir0;
$EndingScheme = "EndingScheme"/.Options[SetAMFOptions];

Print["BlackBoxAMFlow: reducing target integrals."];
time1 = AbsoluteTime[];
{masters, rules} = BlackBoxReduce[jints, {}, AMFSystemDirectory[0]];
time2 = AbsoluteTime[];
Print[StringTemplate["BlackBoxAMFlow: target integrals reduced in `1`s."][ToStringInput[Ceiling[time2-time1]]]];

If[masters==={}, Print["BlackBoxAMFlow: trivial target integrals."];  sol = {},

Print["BlackBoxAMFlow: constructing amflow systems."];
time1 = AbsoluteTime[];
sysids = AMFSystemsSetup[masters];
time2 = AbsoluteTime[];
Print[StringTemplate["BlackBoxAMFlow: amflow systems constructed in `1`s."][ToStringInput[Ceiling[time2-time1]]]];

Print["BlackBoxAMFlow: solving amflow systems."];
time1 = AbsoluteTime[];
sol = AMFSystemsSolution[sysids, epslist];
time2 = AbsoluteTime[];
Print[StringTemplate["BlackBoxAMFlow: amflow systems solved in `1`s."][ToStringInput[Ceiling[time2-time1]]]];

If[!SubsetQ[Keys[sol], masters], Print["BlackBoxAMFlow: some master integrals have not been solved yet."]; Abort[]];
sol = Transpose[masters/.sol];
sol = Transpose@Table[(Values[rules]/.ep -> epslist[[i]]) . sol[[i]], {i, Length[epslist]}];
sol = Thread[Keys[rules] -> sol]];

zeroints = Complement[jints, Keys[rules]];
sol = Join[sol, Thread[zeroints -> ConstantArray[0, {Length[zeroints], Length[epslist]}]]];
If[$DeleteBlackBoxDirectory===True, DeleteDir[$AMFDirectory]];
timef = AbsoluteTime[];
Print[StringTemplate["BlackBoxAMFlow: finished in `1`s."][ToStringInput[Ceiling[timef-times]]]];

sol
];


(* ::Subsubsection::Closed:: *)
(*applications*)


FitEps[epslist_, vlist_, leading_]:=Fit[Transpose[{epslist, vlist}], Power[ep, leading+Range[0, Length@epslist-1]], ep];


GenerateNumericalConfig[goal_, order_]:=Block[{number,eps0,epslist,singlepre,workpre,xorder},
number = Ceiling[5/2*order+2*Length[Loop]];
eps0 = Power[10, -1/2*Length[Loop]-goal*(order+1)^-1];
eps0 = Rationalize[N[eps0, MachinePrecision], eps0/100];
If[number>100, Print["GenerateNumericalConfig: the given order is too large to evaluate."]; Abort[]];
epslist = eps0+Range[number]*eps0/100;
singlepre = Max[Ceiling[(number+2*Length[Loop])*(1/2*Length[Loop]+goal*(order+1)^-1)], 30];
workpre = 2*singlepre;
xorder = 4*singlepre;
{epslist, workpre, xorder}
];


SolveIntegrals[jints_, goal_, order_]:=Block[{time1,epslist0,$WorkingPre,$XOrder,epslist,sol,time2},
Print["SolveIntegrals: please note that the option value of \"WorkingPre\" and \"XOrder\" will not affect this function at all."];
Print["SolveIntegrals: started."];
time1 = AbsoluteTime[];
{epslist0, $WorkingPre, $XOrder} = GenerateNumericalConfig[goal, order];
epslist = epslist0 + 1/2 * (4-$D0);
Print[StringTemplate["SolveIntegrals: integrals will be evaluated at `1` different eps values `2`."][ToStringInput[Length[epslist]], ToStringInput[epslist]]];
Print[StringTemplate["SolveIntegrals: working precision is `1` and truncated order is `2`."][ToStringInput[$WorkingPre], ToStringInput[$XOrder]]];

sol = BlackBoxAMFlow[jints, epslist];

sol = Thread[Keys[sol] -> N[#, goal]]&@Block[{$MinPrecision = $WorkingPre, $MaxPrecision = $WorkingPre, leading, tmp},
leading = -2*Length[Loop];
tmp = FitEps[epslist0, #, leading]&/@Values[sol];
Chop[Normal@Series[tmp, {ep, 0, leading + order}], 10^-$ChopPre]];

time2 = AbsoluteTime[];
Print[StringTemplate["SolveIntegrals: finished in `1`s."][ToStringInput[Ceiling[time2-time1]]]];
sol
];


ExpandGaugeX[dir_]:=Module[{name,template,rule,time},
name = FileNameJoin[{dir, "solve"}];
template = StringToTemplate[{
"If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName//SetDirectory;
Get[`desolver`];
{masters, table} = Get[\"reduction\"];
{mastersde, variables, diffeq} = Get[\"diffeq\"];
{point, boundary} = Get[\"boundary\"];",
"sol[n_]:=Module[{tablecoe,de,bc,masterexp,allexp},
SetDefaultOptions[];
SetGlobalOptions[\"WorkingPre\" -> `wkpre`, \"ChopPre\" -> `cppre`];
SetExpansionOptions[\"XOrder\" -> `xorder`, \"LearnXOrder\" -> `lorder`, \"TestXOrder\" -> `torder`];
tablecoe = Values[table]/.{variables[[1]] -> eta, eps -> boundary[[n,1]]}//Factor;
de = diffeq[[1]]/.{variables[[1]] -> eta, eps -> boundary[[n,1]]}//Factor;
bc = boundary[[n,2]];
LoadSystem[n, de, bc, point[[2]]];
SolveAsyExp[n];
masterexp = masters/.Thread[mastersde -> AsyExp[n]];
allexp = PlusAsyExp@MapThread[TimesAsyExp, {#, masterexp}]&/@tablecoe;
PickZeroRuleS/@allexp];",
"LaunchKernels[`kernel`];
results = ParallelTable[sol[i], {i, Length[boundary]}, DistributedContexts -> All];
CloseKernels[];",
"Put[Thread[Keys[table] -> Transpose[results]], \"solution\"];",
"Quit[];"}];

rule = <|
"desolver" -> ToStringInput[$DESolverPath],
"wkpre" -> ToStringInput[$WorkingPre],
"cppre" -> ToStringInput[$ChopPre],
"xorder" -> ToStringInput[$XOrder],
"lorder" -> ToStringInput[$LearnXOrder],
"torder" -> ToStringInput[$TestXOrder],
"kernel" -> ToStringInput[NThread]
|>;

FileTemplateApply[template, rule, name<>".wl"];
Print["ExpandGaugeX: expanding integrals near 0."];
time = RunCommand[{$WolframPath, "-noprompt", "-script", name<>".wl"}, "log"->name<>".log"];
Print[StringTemplate["ExpandGaugeX: integrals expanded in `1`s."][ToStringInput[Ceiling[time]]]];
];


SolveIntegralsGaugeLink[jints_, goal_, order_]:=Block[{time1,symbol,posi,dir,master,table,extra,masterde,vars,diffeq,epslist0,$WorkingPre,$XOrder,epslist,min,sol,fit,time2},
Print["SolveIntegralsGaugeLink: please note that the option value of \"WorkingPre\" and \"XOrder\" will not affect this function at all."];
Print["SolveIntegralsGaugeLink: started."];
time1 = AbsoluteTime[];
symbol = Symbol[ToStringInput[Family]<>"x"];
SaveGlobalVariables[symbol];
AMFlowInfo["Propagator"] = GenerateSquare[#, symbol]&/@Propagator;
posi = If[!FreeQ[Propagator[[#]], symbol], #, Nothing[]]&/@Range[Length[Propagator]];
If[posi==={}, 
Print["SolveIntegralsGaugeLink: nothing to do with the propagators. Use SolveIntegrals instead."]; 
Return[SolveIntegrals[jints, goal, order]]];

dir = CacheDirectory["solveint_gauge_asyexp"];
Print["SolveIntegralsGaugeLink: temporary family created."];
PrintGlobalVariables[];

{master, table} = BlackBoxReduce[jints, {}, CacheDirectory["solveint_gauge_reduce"]];
extra[jint_]:=Power[symbol, -Total[(List@@jint)[[posi+1]]]];
PutFile[{master, Thread[Keys[table] -> extra/@Keys[table]*Values[table]]}, FileNameJoin[{dir, "reduction"}]];

{masterde, vars, diffeq} = BlackBoxDiffeq[master, {symbol}, CacheDirectory["solveint_gauge_diffeq"]];
PutFile[{masterde, vars, diffeq}, FileNameJoin[{dir, "diffeq"}]];
If[!SubsetQ[masterde, master], Print["SolveIntegralsGaugeLink: some master integrals are not included in the differential equations."]; Abort[]];

{epslist0, $WorkingPre, $XOrder} = GenerateNumericalConfig[goal, order];
epslist = epslist0 + 1/2 * (4-$D0);
Print[StringTemplate["SolveIntegralsGaugeLink: integrals will be evaluated at `1` different eps values `2`."][ToStringInput[Length[epslist]], ToStringInput[epslist]]];
Print[StringTemplate["SolveIntegralsGaugeLink: working precision is `1` and truncated order is `2`."][ToStringInput[$WorkingPre], ToStringInput[$XOrder]]];

min = Block[{factors, zero, rationscale, polelist}, 
factors = FactorList[Times@@(diffeq/.ep -> epslist[[1]]//Denominator//Flatten)][[2;;,1]];
zero[poly_]:=If[#=!={}, symbol/.#, {}]&/@NSolve[poly==0, symbol, WorkingPrecision -> $WorkingPre];
rationscale = Power[10, -20];
polelist = Rationalize[Join@@(zero/@factors), rationscale];
Rationalize[Select[polelist, #=!=0&]//Abs, rationscale]//Min];

AMFlowInfo["Propagator"] = Propagator/.symbol -> 1/10*min;
sol = BlackBoxAMFlow[masterde, epslist, CacheDirectory["solveint_gauge_amflow"]];
If[!SubsetQ[Keys[sol], masterde], Print["SolveIntegralsGaugeLink: some master integrals have not been solved yet."]; Abort[]];
sol = Thread[epslist -> Transpose[masterde/.sol]];
PutFile[{symbol -> 1/10*min, sol}, FileNameJoin[{dir, "boundary"}]];
LoadGlobalVariables[symbol];

ExpandGaugeX[dir];
sol = GetFile[FileNameJoin[{dir, "solution"}]];
fit = Block[{$MinPrecision = $WorkingPre, $MaxPrecision = $WorkingPre, leading, jintsvalue},
leading = -2*Length[Loop];
jintsvalue = FitEps[epslist0, #, leading]&/@Values[sol];
Chop[Series[#, {ep, 0, leading + order}]&/@jintsvalue//Normal, 10^-$ChopPre]];

time2 = AbsoluteTime[];
Print[StringTemplate["SolveIntegralsGaugeLink: finished in `1`s."][ToStringInput[Ceiling[time2-time1]]]];
If[$DeleteBlackBoxDirectory===True, DeleteDir[dir]];
Join[Thread[Keys[sol] -> N[fit, goal]], Thread[Complement[jints, Keys[sol]] -> 0]]
];


(* ::Subsection::Closed:: *)
(*end*)


InitializePackage[];


End[];


EndPackage[];
