(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv18 32)) (_ bv18 64)))))
(check-sat)
