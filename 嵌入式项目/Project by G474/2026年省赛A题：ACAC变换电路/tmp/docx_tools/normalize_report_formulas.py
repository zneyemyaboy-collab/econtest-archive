from __future__ import annotations

from copy import deepcopy
from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Pt
from docx.text.paragraph import Paragraph
from lxml import etree


SOURCE = Path(r"C:\Users\liaoliusheng\Desktop\B5-1组论文_修改版.docx")
OUTPUT = Path(r"C:\Users\liaoliusheng\Desktop\B5-1组论文_公式大括号版.docx")
MML2OMML = Path(r"C:\Program Files\Microsoft Office\root\Office16\MML2OMML.XSL")

MATH_NS = "http://schemas.openxmlformats.org/officeDocument/2006/math"


POWER_ESTIMATE = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mfenced open="{" close=""><mtable columnalign="left">
    <mtr><mtd><mrow>
      <msub><mi>P</mi><mi>o</mi></msub><mo>=</mo><msqrt><mn>3</mn></msqrt>
      <msub><mi>U</mi><mi>o</mi></msub><msub><mi>I</mi><mi>o</mi></msub>
      <mi mathvariant="normal">cos</mi><msub><mi>φ</mi><mi>o</mi></msub>
      <mo>≈</mo><mn>110.9</mn><mtext> W</mtext>
    </mrow></mtd></mtr>
    <mtr><mtd><mrow>
      <msub><mi>P</mi><mi>i</mi></msub><mo>=</mo>
      <mfrac><msub><mi>P</mi><mi>o</mi></msub><mi>η</mi></mfrac>
      <mo>≈</mo><mn>116.7</mn><mtext> W</mtext>
    </mrow></mtd></mtr>
    <mtr><mtd><mrow>
      <msub><mi>I</mi><mi>i</mi></msub><mo>=</mo>
      <mfrac>
        <msub><mi>P</mi><mi>i</mi></msub>
        <mrow><msub><mi>U</mi><mi>i</mi></msub><mi mathvariant="normal">cos</mi><msub><mi>φ</mi><mi>i</mi></msub></mrow>
      </mfrac>
      <mo>≈</mo><mn>3.31</mn><mtext> A</mtext>
    </mrow></mtd></mtr>
  </mtable></mfenced>
</math>
"""


PF_REFERENCE = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mfenced open="{" close=""><mtable columnalign="left">
    <mtr><mtd><mrow>
      <msubsup><mi>i</mi><mi>s</mi><mo>*</mo></msubsup><mo>=</mo>
      <msubsup><mi>i</mi><mi>p</mi><mo>*</mo></msubsup><mi mathvariant="normal">cos</mi><mi>θ</mi>
      <mo>+</mo>
      <msubsup><mi>i</mi><mi>q</mi><mo>*</mo></msubsup><mi mathvariant="normal">sin</mi><mi>θ</mi>
    </mrow></mtd></mtr>
    <mtr><mtd><mrow>
      <msubsup><mi>i</mi><mi>q</mi><mo>*</mo></msubsup><mo>=</mo>
      <msubsup><mi>i</mi><mi>p</mi><mo>*</mo></msubsup><mi mathvariant="normal">tan</mi><mi>φ</mi>
    </mrow></mtd></mtr>
    <mtr><mtd><mrow>
      <mi mathvariant="normal">tan</mi><mi>φ</mi><mo>=</mo>
      <mfrac>
        <msqrt><mrow><mn>1</mn><mo>−</mo><msup><msub><mi>PF</mi><mtext>cmd</mtext></msub><mn>2</mn></msup></mrow></msqrt>
        <msub><mi>PF</mi><mtext>cmd</mtext></msub>
      </mfrac>
    </mrow></mtd></mtr>
  </mtable></mfenced>
</math>
"""


QPR_TRANSFER = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mfenced open="{" close=""><mtable columnalign="left">
    <mtr><mtd><mrow>
      <msub><mi>G</mi><mrow><mtext>QPR</mtext><mo>,</mo><mi>h</mi></mrow></msub><mo>(</mo><mi>s</mi><mo>)</mo>
      <mo>=</mo>
      <msub><mi>K</mi><mrow><mi>p</mi><mo>,</mo><mi>h</mi></mrow></msub>
      <mo>+</mo>
      <mfrac>
        <mrow>
          <mn>2</mn><msub><mi>K</mi><mrow><mi>r</mi><mo>,</mo><mi>h</mi></mrow></msub>
          <msub><mi>ω</mi><mrow><mi>c</mi><mo>,</mo><mi>h</mi></mrow></msub><mi>s</mi>
        </mrow>
        <mrow>
          <msup><mi>s</mi><mn>2</mn></msup>
          <mo>+</mo><mn>2</mn><msub><mi>ω</mi><mrow><mi>c</mi><mo>,</mo><mi>h</mi></mrow></msub><mi>s</mi>
          <mo>+</mo><msup><mrow><mo>(</mo><mi>h</mi><msub><mi>ω</mi><mn>0</mn></msub><mo>)</mo></mrow><mn>2</mn></msup>
        </mrow>
      </mfrac>
    </mrow></mtd></mtr>
    <mtr><mtd><mrow><mi>h</mi><mo>=</mo><mn>1</mn><mo>,</mo><mn>3</mn><mo>,</mo><mn>5</mn><mo>,</mo><mn>7</mn></mrow></mtd></mtr>
  </mtable></mfenced>
</math>
"""


MODULATION = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mrow>
    <mi>m</mi><mo>=</mo>
    <mfrac>
      <mrow><msub><mi>u</mi><mi>s</mi></msub><mo>−</mo><msub><mi>u</mi><mi>i</mi></msub></mrow>
      <msub><mi>U</mi><mtext>dc</mtext></msub>
    </mfrac>
    <mo>,</mo><mspace width="0.8em"/>
    <mo>−</mo><mn>0.95</mn><mo>≤</mo><mi>m</mi><mo>≤</mo><mn>0.95</mn>
  </mrow>
</math>
"""


LINE_RECONSTRUCTION = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mfenced open="{" close=""><mtable columnalign="left">
    <mtr><mtd><mrow>
      <msub><mi>u</mi><mtext>ca</mtext></msub><mo>=</mo><mo>−</mo>
      <mrow><mo>(</mo><msub><mi>u</mi><mtext>ab</mtext></msub><mo>+</mo><msub><mi>u</mi><mtext>bc</mtext></msub><mo>)</mo></mrow>
    </mrow></mtd></mtr>
    <mtr><mtd><mrow>
      <msub><mi>v</mi><mi>α</mi></msub><mo>=</mo>
      <mfrac>
        <mrow><mn>2</mn><msub><mi>u</mi><mtext>ab</mtext></msub><mo>+</mo><msub><mi>u</mi><mtext>bc</mtext></msub></mrow>
        <mn>3</mn>
      </mfrac>
      <mo>,</mo><mspace width="0.8em"/>
      <msub><mi>v</mi><mi>β</mi></msub><mo>=</mo>
      <mfrac><msub><mi>u</mi><mtext>bc</mtext></msub><msqrt><mn>3</mn></msqrt></mfrac>
    </mrow></mtd></mtr>
  </mtable></mfenced>
</math>
"""


PHASE_REFERENCE = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mrow>
    <msubsup><mi>V</mi><mrow><mtext>ph</mtext><mo>,</mo><mtext>pk</mtext></mrow><mo>*</mo></msubsup>
    <mo>=</mo>
    <msqrt><mfrac><mn>2</mn><mn>3</mn></mfrac></msqrt>
    <msubsup><mi>U</mi><mi>o</mi><mo>*</mo></msubsup>
    <mi>r</mi><mo>(</mo><mi>t</mi><mo>)</mo>
  </mrow>
</math>
"""


ALPHA_BETA_CONTROL = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mfenced open="{" close=""><mtable columnalign="left">
    <mtr><mtd><mrow>
      <msubsup><mi>u</mi><mi>α</mi><mo>*</mo></msubsup><mo>=</mo>
      <msubsup><mi>v</mi><mi>α</mi><mo>*</mo></msubsup>
      <mo>+</mo><msub><mi>K</mi><mtext>inv</mtext></msub>
      <msub><mi>G</mi><mtext>QPR</mtext></msub><mo>(</mo><mi>s</mi><mo>)</mo>
      <mrow><mo>(</mo><msubsup><mi>v</mi><mi>α</mi><mo>*</mo></msubsup><mo>−</mo><msub><mi>v</mi><mi>α</mi></msub><mo>)</mo></mrow>
    </mrow></mtd></mtr>
    <mtr><mtd><mrow>
      <msubsup><mi>u</mi><mi>β</mi><mo>*</mo></msubsup><mo>=</mo>
      <msubsup><mi>v</mi><mi>β</mi><mo>*</mo></msubsup>
      <mo>+</mo><msub><mi>K</mi><mtext>inv</mtext></msub>
      <msub><mi>G</mi><mtext>QPR</mtext></msub><mo>(</mo><mi>s</mi><mo>)</mo>
      <mrow><mo>(</mo><msubsup><mi>v</mi><mi>β</mi><mo>*</mo></msubsup><mo>−</mo><msub><mi>v</mi><mi>β</mi></msub><mo>)</mo></mrow>
    </mrow></mtd></mtr>
  </mtable></mfenced>
</math>
"""


SVPWM_LIMIT = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mrow>
    <msub><mi>U</mi><mrow><mi>o</mi><mo>,</mo><mtext>max</mtext></mrow></msub>
    <mo>≈</mo>
    <mfrac><msub><mi>U</mi><mtext>dc</mtext></msub><msqrt><mn>2</mn></msqrt></mfrac>
    <mo>=</mo><mfrac><mn>60</mn><msqrt><mn>2</mn></msqrt></mfrac>
    <mo>≈</mo><mn>42.4</mn><mtext> V</mtext>
  </mrow>
</math>
"""


REGULATION = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mfenced open="{" close=""><mtable columnalign="left">
    <mtr><mtd><mrow>
      <msub><mi>S</mi><mi>I</mi></msub><mo>=</mo>
      <mfrac>
        <mfenced open="|" close="|"><mrow><msub><mi>U</mi><mtext>o2</mtext></msub><mo>−</mo><msub><mi>U</mi><mtext>o1</mtext></msub></mrow></mfenced>
        <msub><mi>U</mi><mtext>o1</mtext></msub>
      </mfrac>
      <mo>×</mo><mn>100</mn><mo>%</mo>
    </mrow></mtd></mtr>
    <mtr><mtd><mrow>
      <msub><mi>S</mi><mi>U</mi></msub><mo>=</mo>
      <mfrac>
        <mfenced open="|" close="|"><mrow><msub><mi>U</mi><mtext>o2</mtext></msub><mo>−</mo><msub><mi>U</mi><mtext>o1</mtext></msub></mrow></mfenced>
        <msub><mi>U</mi><mtext>o1</mtext></msub>
      </mfrac>
      <mo>×</mo><mn>100</mn><mo>%</mo>
    </mrow></mtd></mtr>
  </mtable></mfenced>
</math>
"""


LOSS_ESTIMATE = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mfenced open="{" close=""><mtable columnalign="left">
    <mtr><mtd><mrow>
      <msub><mi>P</mi><mtext>cond</mtext></msub><mo>≈</mo>
      <msubsup><mi>I</mi><mtext>rms</mtext><mn>2</mn></msubsup>
      <msub><mi>R</mi><mtext>DS(on)</mtext></msub>
    </mrow></mtd></mtr>
    <mtr><mtd><mrow>
      <msub><mi>P</mi><mtext>sw</mtext></msub><mo>≈</mo>
      <mfrac><mn>1</mn><mn>2</mn></mfrac>
      <msub><mi>U</mi><mtext>DS</mtext></msub>
      <msub><mi>I</mi><mi>D</mi></msub>
      <mrow><mo>(</mo><msub><mi>t</mi><mi>r</mi></msub><mo>+</mo><msub><mi>t</mi><mi>f</mi></msub><mo>)</mo></mrow>
      <msub><mi>f</mi><mi>s</mi></msub>
    </mrow></mtd></mtr>
  </mtable></mfenced>
</math>
"""


VDDA_FORMULA = r"""
<math xmlns="http://www.w3.org/1998/Math/MathML" display="block">
  <mrow>
    <msub><mi>V</mi><mtext>DDA</mtext></msub><mo>=</mo>
    <msub><mi>V</mi><mrow><mtext>REFINT</mtext><mo>,</mo><mtext>CAL</mtext></mrow></msub>
    <mo>×</mo>
    <mfrac>
      <msub><mi>N</mi><mrow><mtext>REFINT</mtext><mo>,</mo><mtext>CAL</mtext></mrow></msub>
      <msub><mi>N</mi><mtext>REFINT</mtext></msub>
    </mfrac>
  </mrow>
</math>
"""


def find_paragraph(document: Document, text: str) -> Paragraph:
    for paragraph in document.paragraphs:
        if paragraph.text.strip() == text:
            return paragraph
    raise RuntimeError(f"未找到段落：{text}")


def next_paragraph(document: Document, paragraph: Paragraph) -> Paragraph:
    paragraphs = document.paragraphs
    for index, candidate in enumerate(paragraphs):
        if candidate._p is paragraph._p:
            return paragraphs[index + 1]
    raise RuntimeError(f"无法定位下一段：{paragraph.text}")


def clear_content(paragraph: Paragraph) -> None:
    for child in list(paragraph._p):
        if child.tag != qn("w:pPr"):
            paragraph._p.remove(child)


def replace_text(paragraph: Paragraph, text: str) -> None:
    source_run = paragraph.runs[0] if paragraph.runs else None
    source_rpr = deepcopy(source_run._r.rPr) if source_run is not None and source_run._r.rPr is not None else None
    clear_content(paragraph)
    run = paragraph.add_run(text)
    if source_rpr is not None:
        run._r.insert(0, source_rpr)


def make_formula_paragraph_after(reference: Paragraph) -> Paragraph:
    new_p = deepcopy(reference._p)
    for child in list(new_p):
        if child.tag != qn("w:pPr"):
            new_p.remove(child)
    reference._p.addnext(new_p)
    return Paragraph(new_p, reference._parent)


def configure_formula_paragraph(paragraph: Paragraph) -> None:
    paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    fmt = paragraph.paragraph_format
    fmt.first_line_indent = Pt(0)
    fmt.left_indent = Pt(0)
    fmt.right_indent = Pt(0)
    fmt.line_spacing = 1.0
    fmt.space_before = Pt(3)
    fmt.space_after = Pt(3)
    fmt.keep_together = True


def mathml_to_omml(transform: etree.XSLT, mathml: str):
    math_root = etree.fromstring(mathml.encode("utf-8"))
    result = transform(math_root).getroot()
    if result.tag == f"{{{MATH_NS}}}oMathPara":
        props = result.find(f"{{{MATH_NS}}}oMathParaPr")
        if props is None:
            props = OxmlElement("m:oMathParaPr")
            result.insert(0, props)
        jc = props.find(f"{{{MATH_NS}}}jc")
        if jc is None:
            jc = OxmlElement("m:jc")
            props.append(jc)
        jc.set(qn("m:val"), "centerGroup")
    return deepcopy(result)


def set_formula(paragraph: Paragraph, transform: etree.XSLT, mathml: str) -> None:
    clear_content(paragraph)
    configure_formula_paragraph(paragraph)
    paragraph._p.append(mathml_to_omml(transform, mathml))


def protect_equation_pagination(document: Document) -> None:
    """防止原报告中的旧公式对象或原生公式被分页截成上下两半。"""
    paragraphs = document.paragraphs
    for index, paragraph in enumerate(paragraphs):
        local_names = {etree.QName(element).localname for element in paragraph._p.iter()}
        if not ({"oMath", "oMathPara", "OLEObject"} & local_names):
            continue
        paragraph.paragraph_format.keep_together = True
        if index > 0 and paragraphs[index - 1].text.rstrip().endswith(("如下：", "关系为：", "由公式")):
            paragraphs[index - 1].paragraph_format.keep_with_next = True


def main() -> None:
    if not SOURCE.exists():
        raise FileNotFoundError(SOURCE)
    if not MML2OMML.exists():
        raise FileNotFoundError(MML2OMML)

    document = Document(str(SOURCE))
    transform = etree.XSLT(etree.parse(str(MML2OMML)))

    power_body = find_paragraph(
        document,
        "额定负载为三相对称电阻负载，输出功率因数近似为1。当线电压为32 V、线电流为2 A时，输出有功功率约为110.9 W。按照效率不低于95%、输入功率因数不低于0.98估算，输入电流有效值约为3.31 A，峰值约为4.68 A。程序将网侧电流参考矢量峰值限制为7 A，既覆盖额定和动态工况，又为过载及保护保留裕量。",
    )
    power_formula = make_formula_paragraph_after(power_body)
    set_formula(power_formula, transform, POWER_ESTIMATE)

    pf_body = find_paragraph(
        document,
        "为实现输入功率因数调节，将电流参考分解为有功分量和无功分量。功率因数指令为1时，无功分量为零，网侧电流与基波电压同相；降低功率因数指令时，按给定方向叠加正交无功分量，并在7 A矢量圆内限幅，避免低功率因数时电流参考无限增大。",
    )
    pf_formula = next_paragraph(document, pf_body)
    set_formula(pf_formula, transform, PF_REFERENCE)

    set_formula(
        find_paragraph(
            document,
            "G_QPR,h(s)=Kₚ,h+[2Kᵣ,hωc,h s]/[s²+2ωc,h s+(hω₀)²]，h=1，3，5，7",
        ),
        transform,
        QPR_TRANSFER,
    )
    set_formula(
        find_paragraph(document, "m=[uₛ−uᵢ]/Udc，−0.95≤m≤0.95"),
        transform,
        MODULATION,
    )

    theory_line_body = find_paragraph(
        document,
        "三相逆变侧采用静止αβ坐标系电压闭环。三相三线系统满足u_ab+u_bc+u_ca=0，因此只需采集u_ab、u_bc两路线电压，即可重构第三路线电压以及αβ反馈量。该方法减少了采样通道，同时避免使用不可观测的零序相电压作为闭环反馈。",
    )
    replace_text(
        theory_line_body,
        "三相逆变侧采用静止αβ坐标系电压闭环。三相三线系统的三路线电压瞬时和为零，因此只需采集ab、bc两路线电压，即可重构ca线电压以及αβ反馈量。该方法减少了采样通道，同时避免使用不可观测的零序相电压作为闭环反馈。",
    )
    set_formula(
        find_paragraph(document, "u_ca=−(u_ab+u_bc)，vα=(2u_ab+u_bc)/3，vβ=u_bc/√3"),
        transform,
        LINE_RECONSTRUCTION,
    )

    phase_formula = find_paragraph(
        document,
        "Vph,pk*=√(2/3)Uₒ*·r(t)，uα*=vα*+KinvG_QPR(s)(vα*−vα)，uβ*=vβ*+KinvG_QPR(s)(vβ*−vβ)",
    )
    set_formula(phase_formula, transform, PHASE_REFERENCE)
    control_formula = make_formula_paragraph_after(phase_formula)
    set_formula(control_formula, transform, ALPHA_BETA_CONTROL)

    svpwm_body = find_paragraph(
        document,
        "SVPWM线性区内可获得的基波线电压有效值上限近似为Udc/√2。母线为60 V时理论上限约42.4 V，高于32 V目标值，能为器件压降、死区和负载突变保留足够调节裕量。程序还按实测母线电压动态限制参考矢量，母线短时下跌时先减小调制指令，避免进入深度过调制。",
    )
    replace_text(
        svpwm_body,
        "SVPWM线性区内可获得的基波线电压有效值上限约为直流母线电压的0.707倍。母线为60 V时理论上限约42.4 V，高于32 V目标值，能为器件压降、死区和负载突变保留足够调节裕量。程序还按实测母线电压动态限制参考矢量，母线短时下跌时先减小调制指令，避免进入深度过调制。",
    )
    set_formula(
        find_paragraph(document, "Uₒ,max≈Udc/√2=60/√2≈42.4 V"),
        transform,
        SVPWM_LIMIT,
    )
    set_formula(
        find_paragraph(document, "S_I=|Uₒ₂−Uₒ₁|/Uₒ₁×100%；S_U=|Uₒ₂−Uₒ₁|/Uₒ₁×100%"),
        transform,
        REGULATION,
    )

    loss_body = find_paragraph(
        document,
        "系统损耗主要由MOSFET导通损耗、开关损耗、滤波电感铜损与磁芯损耗、驱动及辅助电源损耗构成。器件选型应优先采用低导通电阻、低栅极电荷的100 V MOSFET和低损耗磁性器件，并通过足够的栅极驱动电流缩短开关过渡时间。额定工况下应重点核算Pcond≈I_rms²RDS(on)以及Psw≈UdsId(tr+tf)fs/2，效率计算还必须计入控制与辅助电源耗能。",
    )
    replace_text(
        loss_body,
        "系统损耗主要由MOSFET导通损耗、开关损耗、滤波电感铜损与磁芯损耗、驱动及辅助电源损耗构成。器件选型应优先采用低导通电阻、低栅极电荷的100 V MOSFET和低损耗磁性器件，并通过足够的栅极驱动电流缩短开关过渡时间。额定工况下应重点核算导通损耗和开关损耗，效率计算还必须计入控制与辅助电源耗能。",
    )
    loss_formula = make_formula_paragraph_after(loss_body)
    set_formula(loss_formula, transform, LOSS_ESTIMATE)

    adc_body = find_paragraph(
        document,
        "HRTIM Timer A的CMP3事件产生TRG1，同步触发五个ADC并以DMA循环方式更新采样缓冲区。ADC1采集网侧电压，ADC2采集网侧电流，ADC3采集直流母线电压，ADC4、ADC5分别采集逆变线电压u_ab、u_bc；u_ca由瞬时量u_ca=−(u_ab+u_bc)重构。只有ADC1～ADC3在同一拍均完成后才进入Control_UpdateISR，避免控制器使用跨周期数据。",
    )
    replace_text(
        adc_body,
        "HRTIM Timer A的CMP3事件产生TRG1，同步触发五个ADC并以DMA循环方式更新采样缓冲区。ADC1采集网侧电压，ADC2采集网侧电流，ADC3采集直流母线电压，ADC4、ADC5分别采集逆变侧ab、bc线电压，并依据三相三线约束重构ca线电压。只有ADC1～ADC3在同一拍均完成后才进入Control_UpdateISR，避免控制器使用跨周期数据。",
    )

    vref_body = find_paragraph(
        document,
        "上电后先在PWM未投入时逐通道完成零偏校准，交流量均先转为浮点数再减去实测偏置，避免无符号下溢。ADC4的第二转换序列采集芯片内部VREFINT，1024点平均后在主循环中计算实际VDDA，并经慢速低通更新ADC4、ADC5的伏/码比例；ADC1～ADC3仍使用原有固定参考，因而该补偿只修正三相线电压反馈，不改变已标定的整流侧采样链路。",
    )
    replace_text(
        vref_body,
        "上电后先在PWM未投入时逐通道完成零偏校准，交流量均先转为浮点数再减去实测偏置，避免无符号下溢。ADC4的第二转换序列采集芯片内部VREFINT，1024点平均后在主循环中计算实际VDDA，并经慢速低通更新ADC4、ADC5的伏/码比例；ADC1～ADC3仍使用原有固定参考，因而该补偿只修正三相线电压反馈，不改变已标定的整流侧采样链路。计算式中的标定参考电压、出厂标定码和实时平均码均按芯片数据手册定义。",
    )
    vdda_formula = find_paragraph(
        document, "VDDA=VREFINT_CAL_VREF×VREFINT_CAL/VREFINT_DATA"
    )
    set_formula(vdda_formula, transform, VDDA_FORMULA)
    # 该分式位于长段落之后，显式换页可避免 Word 在页脚上方裁掉分母。
    vdda_formula.paragraph_format.page_break_before = True
    vdda_formula.paragraph_format.keep_with_next = True

    meter_body = find_paragraph(
        document,
        "网侧电压、电流和三路线电压采用RMS窗口计算，母线电压采用平均值显示；有功功率由u_s·i_s块平均得到，并与电压、电流有效值共同计算实测输入功率因数。PWM比较值更新后，程序重新收集整流桥和三相桥的开关沿，将下一拍ADC触发点放在最大无开关间隙的中点，以降低开关噪声对闭环的影响。",
    )
    replace_text(
        meter_body,
        "网侧电压、电流和三路线电压采用RMS窗口计算，母线电压采用平均值显示；有功功率由网侧电压与网侧电流瞬时乘积的块平均得到，并与电压、电流有效值共同计算实测输入功率因数。PWM比较值更新后，程序重新收集整流桥和三相桥的开关沿，将下一拍ADC触发点放在最大无开关间隙的中点，以降低开关噪声对闭环的影响。",
    )

    inv_body = find_paragraph(
        document,
        "逆变器内部振荡器根据30 Hz或60 Hz档位更新相位，频率切换时同步重算α、β轴QPR系数并清除旧状态。30 Hz采用1 s线性幅值斜坡，60 Hz采用0.08 s一阶软启动。程序由u_ab、u_bc重构αβ反馈，先进行幅值和相关极性自检，只有闭环已请求且反馈确认有效时才注入QPR修正；未确认或开环运行时保持纯基准前馈并持续清零QPR，防止带着历史积分突然切环。",
    )
    replace_text(
        inv_body,
        "逆变器内部振荡器根据30 Hz或60 Hz档位更新相位，频率切换时同步重算α、β轴QPR系数并清除旧状态。30 Hz采用1 s线性幅值斜坡，60 Hz采用0.08 s一阶软启动。程序由ab、bc两路线电压重构αβ反馈，先进行幅值和相关极性自检，只有闭环已请求且反馈确认有效时才注入QPR修正；未确认或开环运行时保持纯基准前馈并持续清零QPR，防止带着历史积分突然切环。",
    )

    protect_equation_pagination(document)
    document.core_properties.subject = "AC-AC变换电路：系统理论分析、程序设计与规范公式"
    document.save(str(OUTPUT))
    print(OUTPUT)


if __name__ == "__main__":
    main()
