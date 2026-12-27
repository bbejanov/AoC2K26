
using RowEchelon
using Random

names = ["A", "B", "C", "D", "E", "F", "G", "H", "S", "X"]
shuffle!(names)
inds = Dict(names .=> 1:length(names))
Mat = zeros(9, length(names) + 2)

eq = 0
# 1. A = 0,2
eq += 1
Mat[eq, inds["A"]] = 1
Mat[eq, end-1] = 0
Mat[eq, end] = 2
# 2. S = 1,0
eq += 1
Mat[eq, inds["S"]] = 1
Mat[eq, end-1] = 1
Mat[eq, end] = 0
# 3. D is +1,0 from S
eq += 1
Mat[eq, inds["D"]] = 1
Mat[eq, inds["S"]] = -1
Mat[eq, end-1] = 1
Mat[eq, end] = 0
# 4. A is between B and C
eq += 1
Mat[eq, inds["A"]] = 2
Mat[eq, inds["B"]] = -1
Mat[eq, inds["C"]] = -1
Mat[eq, end-1] = 0
Mat[eq, end] = 0
# 5. D is between B and E
eq += 1
Mat[eq, inds["D"]] = 2
Mat[eq, inds["B"]] = -1
Mat[eq, inds["E"]] = -1
Mat[eq, end-1] = 0
Mat[eq, end] = 0
# 6. C is between D and E
eq += 1
Mat[eq, inds["C"]] = 2
Mat[eq, inds["D"]] = -1
Mat[eq, inds["E"]] = -1
Mat[eq, end-1] = 0
Mat[eq, end] = 0
# 7. X is -10,8 from E
eq += 1
Mat[eq, inds["X"]] = 1
Mat[eq, inds["E"]] = -1
Mat[eq, end-1] = -10
Mat[eq, end] = 8
# 8. G is between C and F
eq += 1
Mat[eq, inds["G"]] = 2
Mat[eq, inds["C"]] = -1
Mat[eq, inds["F"]] = -1
Mat[eq, end-1] = 0
Mat[eq, end] = 0
# 9. H is between E and F
eq += 1
Mat[eq, inds["H"]] = 2
Mat[eq, inds["E"]] = -1
Mat[eq, inds["F"]] = -1
Mat[eq, end-1] = 0
Mat[eq, end] = 0


display(reshape(names, 1, :))
display(Mat)
rref(Mat)