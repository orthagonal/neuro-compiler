(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv32 32)) (_ bv32 64)))))
(check-sat)
