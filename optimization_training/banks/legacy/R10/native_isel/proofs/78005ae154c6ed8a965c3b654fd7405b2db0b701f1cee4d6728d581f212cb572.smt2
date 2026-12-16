(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv8 32)) (_ bv8 64)))))
(check-sat)
